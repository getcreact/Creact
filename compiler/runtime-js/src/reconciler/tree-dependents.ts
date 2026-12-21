import type {CrContextDependents, CrInstance, CrParent} from "./instance-types.js";
import {refreshHostProps} from "./node-props.js";
import {readsVarScope} from "./style/element-style.js";
import {varScopeOf} from "./style/var-scope.js";

type CrProps = Readonly<Record<string, unknown>>;

const NONE_TRACKED: readonly CrInstance[] = Object.freeze([]);

const varDependents = new Set<CrInstance>();

let contextDependents: CrContextDependents | null = null;

export function setContextDependents(next: CrContextDependents | null): void {
  contextDependents = next;
}

export function dependsOnTree(node: CrInstance): boolean {
  if (contextDependents?.watchesTree(node)) return true;

  return readsVarScope(node.rawProps);
}

export function forgetTreeDependencies(node: CrInstance): void {
  varDependents.delete(node);
  contextDependents?.forget(node);
}

export function trackTreeDependencies(node: CrInstance): void {
  varDependents.delete(node);
  if (readsVarScope(node.rawProps)) varDependents.add(node);

  contextDependents?.track(node);
}

function depthOf(node: CrInstance): number {
  let depth = 0;
  for (let parent = node.parent; parent; parent = parent.parent) depth++;

  return depth;
}

function isInside(node: CrInstance, ancestor: CrParent): boolean {
  for (let parent = node.parent; parent; parent = parent.parent) if (parent === ancestor) return true;

  return false;
}

export function collectInside(ancestor: CrParent, candidates: Iterable<CrInstance>, out: Set<CrInstance>): void {
  for (const node of candidates) if (isInside(node, ancestor)) out.add(node);
}

function topDown(nodes: Set<CrInstance>): CrInstance[] {
  return [...nodes].sort((a, b) => depthOf(a) - depthOf(b));
}

function restyleVarDependentsInside(ancestor: CrParent): void {
  if (varDependents.size === 0) return;

  const affected = new Set<CrInstance>();
  collectInside(ancestor, varDependents, affected);
  for (const node of topDown(affected)) refreshHostProps(node);
}

export function restyleNode(node: CrInstance): void {
  const scope = varScopeOf(node);
  refreshHostProps(node);
  if (varScopeOf(node) !== scope) restyleVarDependentsInside(node);
}

export function restyleAll(nodes: Set<CrInstance>): void {
  for (const node of topDown(nodes)) restyleNode(node);
}

export function restyleDescendantsWatching(ancestor: CrParent, classes: Iterable<string>, stateChanged: boolean): void {
  contextDependents?.restyleDescendantsWatching(ancestor, classes, stateChanged);
}

export function restyleHasDependents(node: CrParent): void {
  contextDependents?.restyleHasDependents(node);
}

export function restyleSiblingsWatching(node: CrInstance): void {
  contextDependents?.restyleSiblingsWatching(node);
}

export function noteChildrenChanged(parent: CrParent): void {
  contextDependents?.childrenChanged(parent);
}

export function noteElementUpdated(node: CrInstance, before: CrProps, beforeKey: string): void {
  contextDependents?.elementUpdated(node, before, beforeKey);
}

export function registeredDependentCount(): number {
  return new Set([...(contextDependents?.tracked() ?? NONE_TRACKED), ...varDependents]).size;
}

export function clearTreeDependencies(): void {
  varDependents.clear();
  contextDependents?.clear();
}
