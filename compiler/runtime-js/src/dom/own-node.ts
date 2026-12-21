import type {CrInstance} from "../reconciler/instance-types.js";
import type {CrElement} from "./element.js";
import {isRoot} from "./tree.js";

export function ownNode(element: CrElement, tag: string): CrInstance | null {
  const node = element.__crNode;

  return isRoot(node) || element.localName !== tag ? null : node;
}

export function requireOwnNode(element: CrElement, tag: string, member: string): CrInstance {
  const node = ownNode(element, tag);
  if (!node) {
    throw new TypeError(`element.${member} is not a function: only <${tag}> elements have it, this is <${element.localName}>`);
  }

  return node;
}
