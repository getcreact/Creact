import type {CrInstance, CrParent} from "../instance-types.js";
import {isHostInstance} from "../node.js";
import {nodeForHandle, registeredNodes} from "../node-registry.js";
import {elementTag, reactPropsOf} from "./element-record.js";

const HOST_COMPONENT = 5;

interface CrFiberLike {
  readonly tag: number;
  readonly return: CrFiberLike | null;
  readonly stateNode: unknown;
}

export function isInstance(value: unknown): value is CrInstance {
  return typeof value === "object" && value !== null && "kind" in value && "hostHandle" in value;
}

export function isMounted(node: CrInstance): boolean {
  return nodeForHandle(node.hostHandle) === node;
}

export function hostParentOf(node: CrInstance): CrInstance | null {
  const parent = node.parent;

  return parent && isHostInstance(parent) ? parent : null;
}

export function hostAncestorWithTag(node: CrInstance, tag: string): CrInstance | null {
  for (let ancestor = hostParentOf(node); ancestor; ancestor = hostParentOf(ancestor)) {
    if (elementTag(ancestor) === tag) return ancestor;
  }

  return null;
}

export function isDisabledControl(node: CrInstance): boolean {
  if (reactPropsOf(node).disabled) return true;

  for (let ancestor = hostParentOf(node); ancestor; ancestor = hostParentOf(ancestor)) {
    if (elementTag(ancestor) === "fieldset" && reactPropsOf(ancestor).disabled) return true;
  }

  return false;
}

export function acceptsUserInput(node: CrInstance): boolean {
  return !isDisabledControl(node) && !reactPropsOf(node).readOnly;
}

export function elementById(id: string): CrInstance | null {
  for (const node of registeredNodes()) if (reactPropsOf(node).id === id) return node;

  return null;
}

export function reactParentOf(node: CrInstance): CrInstance | null {
  const fiber = node.element?.fiber as CrFiberLike | null | undefined;
  if (!fiber) return hostParentOf(node);

  for (let ancestor = fiber.return; ancestor; ancestor = ancestor.return) {
    if (ancestor.tag === HOST_COMPONENT && isInstance(ancestor.stateNode)) return ancestor.stateNode;
  }

  return null;
}

export function reactPathFrom(node: CrInstance): CrInstance[] {
  const path: CrInstance[] = [];
  for (let current: CrInstance | null = node; current; current = reactParentOf(current)) path.push(current);

  return path;
}

export function isPortalTop(node: CrInstance): boolean {
  const host: CrParent | null = node.parent;
  const react = reactParentOf(node);
  if (react === null) return host !== null && isInstance(host);

  return react !== host;
}
