import {handleOf} from "../../dom/handle.js";
import {isRoot} from "../../dom/tree.js";
import type {CrInstance, CrParent} from "../instance-types.js";
import {nodeForHandle} from "../node-registry.js";
import {nodeOfPublicInstance} from "../public-instance.js";
import {isInstance} from "./element-tree.js";

export function nodeFromTarget(target: unknown): CrParent | null {
  if (isParent(target)) return target;

  const node = nodeOfPublicInstance(target);
  if (node) return node;

  let handle = handleOf(target);
  if (handle === 0 && target && typeof target === "object") {
    const value = (target as {valueOf?: () => unknown}).valueOf?.();
    if (typeof value === "number") handle = value;
  }

  return handle === 0 ? null : (nodeForHandle(handle) ?? null);
}

export function instanceFromTarget(target: unknown): CrInstance | null {
  const node = nodeFromTarget(target);

  return node && !isRoot(node) ? node : null;
}

function isParent(value: unknown): value is CrParent {
  return isInstance(value) || isRoot(value as CrParent);
}
