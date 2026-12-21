import {deferToCommitEnd} from "./commit-batch.js";
import type {CrContextDependents, CrInstance, CrParent} from "./instance-types.js";
import {isHostInstance} from "./node.js";
import {ancestorWatchOf, contextFacts, watchedAttrsChanged, watchedClassesChanged} from "./style/context-matcher.js";
import type {CrAncestorWatch} from "./style/context-watch.js";
import {tagOfProps} from "./style/element-tag.js";
import {forgetSiblingPositions} from "./style/sibling-positions.js";
import {collectInside, restyleAll, setContextDependents} from "./tree-dependents.js";

const dependentsByClass = new Map<string, Set<CrInstance>>();

const dependentsByAttr = new Map<string, Set<CrInstance>>();

const anyStateDependents = new Set<CrInstance>();

const structureDependents = new Set<CrInstance>();

const hasDependents = new Set<CrInstance>();

const hasContextDependents = new Set<CrInstance>();

const watches = new Map<CrInstance, CrAncestorWatch>();

function dependentsOf(map: Map<string, Set<CrInstance>>, key: string): Set<CrInstance> {
  let dependents = map.get(key);
  if (!dependents) {
    dependents = new Set();
    map.set(key, dependents);
  }

  return dependents;
}

function watchOf(node: CrInstance): CrAncestorWatch | null {
  return ancestorWatchOf(node.classKey, tagOfProps(node.rawProps));
}

function watchesTree(node: CrInstance): boolean {
  return watchOf(node) !== null;
}

function dropWatch(node: CrInstance, watch: CrAncestorWatch): void {
  watches.delete(node);
  anyStateDependents.delete(node);
  structureDependents.delete(node);
  hasDependents.delete(node);
  hasContextDependents.delete(node);
  for (const className of watch.classes) dependentsByClass.get(className)?.delete(node);
  for (const attr of watch.attrs) dependentsByAttr.get(attr)?.delete(node);
}

function forget(node: CrInstance): void {
  const watch = watches.get(node);
  if (watch) dropWatch(node, watch);
}

function track(node: CrInstance): void {
  const previous = watches.get(node);
  if (previous) dropWatch(node, previous);

  const watch = watchOf(node);
  if (!watch) return;

  watches.set(node, watch);
  if (watch.anyState) anyStateDependents.add(node);

  if (watch.structure) structureDependents.add(node);

  if (watch.has) hasDependents.add(node);

  if (watch.hasInContext) hasContextDependents.add(node);

  for (const className of watch.classes) dependentsOf(dependentsByClass, className).add(node);
  for (const attr of watch.attrs) dependentsOf(dependentsByAttr, attr).add(node);
}

function restyleDescendantsWatching(ancestor: CrParent, classes: Iterable<string>, stateChanged: boolean, attrs: Iterable<string> = []): void {
  const affected = new Set<CrInstance>();
  for (const className of classes) collectInside(ancestor, dependentsByClass.get(className) ?? [], affected);
  for (const attr of attrs) collectInside(ancestor, dependentsByAttr.get(attr) ?? [], affected);
  if (stateChanged) collectInside(ancestor, anyStateDependents, affected);

  restyleAll(affected);
}

function restyleHasDependents(node: CrParent): void {
  if (hasDependents.size === 0 && hasContextDependents.size === 0) return;

  const affected = new Set<CrInstance>();
  for (let ancestor: CrParent | null = node; ancestor; ancestor = ancestor.parent) {
    if (isHostInstance(ancestor) && hasDependents.has(ancestor)) affected.add(ancestor);
  }

  for (const dependent of hasContextDependents) affected.add(dependent);
  restyleAll(affected);
}

function restyleStructureInside(parent: CrParent): void {
  if (structureDependents.size === 0) return;

  const affected = new Set<CrInstance>();
  if (isHostInstance(parent) && structureDependents.has(parent)) affected.add(parent);

  collectInside(parent, structureDependents, affected);
  restyleAll(affected);
}

function restyleAfterChildrenChanged(parent: CrParent): void {
  restyleStructureInside(parent);
  restyleHasDependents(parent);
}

function childrenChanged(parent: CrParent): void {
  forgetSiblingPositions(parent.children);
  deferToCommitEnd(restyleAfterChildrenChanged, parent);
}

function restyleSiblingsWatching(node: CrInstance): void {
  if (!contextFacts()?.siblings || !node.parent) return;

  restyleStructureInside(node.parent);
}

function elementUpdated(node: CrInstance, before: Readonly<Record<string, unknown>>, beforeKey: string): void {
  const facts = contextFacts();
  const watchesAncestors = facts !== null && (facts.ancestorClasses.size > 0 || facts.ancestorAttrs.size > 0);
  if (!watchesAncestors && hasDependents.size === 0 && hasContextDependents.size === 0) return;

  const classes = watchedClassesChanged(beforeKey, node.classKey);
  const attrs = watchedAttrsChanged(before, node.rawProps);
  if (classes.length > 0 || attrs.length > 0) {
    restyleDescendantsWatching(node, classes, false, attrs);
    restyleSiblingsWatching(node);
  }

  restyleHasDependents(node);
}

function clear(): void {
  dependentsByClass.clear();
  dependentsByAttr.clear();
  anyStateDependents.clear();
  structureDependents.clear();
  hasDependents.clear();
  hasContextDependents.clear();
  watches.clear();
}

const contextDependents: CrContextDependents = {
  watchesTree,
  track,
  forget,
  elementUpdated,
  childrenChanged,
  restyleDescendantsWatching,
  restyleSiblingsWatching,
  restyleHasDependents,
  tracked: () => watches.keys(),
  clear,
};

export function installContextDependents(): void {
  setContextDependents(contextDependents);
}
