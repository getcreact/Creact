import type {CrInstance} from "../reconciler/instance-types.js";
import {classTokens} from "./attributes.js";
import {type CrElement, elementFor, elementOrNull, nodeOf, queryIn} from "./element.js";
import {defineMembers} from "./member-definition.js";
import {parseSelector, selectorMatches} from "./selector.js";
import {type CrDomNode, elementChildren, elementSibling, findElements, isInclusiveAncestor} from "./tree.js";
import {warnOnce} from "./warn.js";

function hasClasses(node: CrInstance, wanted: readonly string[]): boolean {
  const tokens = classTokens(node.rawProps);

  return wanted.every((name) => tokens.includes(name));
}

function ignoredTreeWrite(method: string): void {
  warnOnce(`element.${method}() is not supported on native: the tree is owned by React`);
}

const treeMembers: ThisType<CrElement> = {
  get parentElement(): CrElement | null {
    return elementOrNull(this.__crNode.parent);
  },

  get children(): CrElement[] {
    return elementChildren(this.__crNode).map(elementFor);
  },

  get childElementCount(): number {
    return elementChildren(this.__crNode).length;
  },

  get firstElementChild(): CrElement | null {
    return elementOrNull(elementChildren(this.__crNode)[0]);
  },

  get lastElementChild(): CrElement | null {
    const children = elementChildren(this.__crNode);

    return elementOrNull(children[children.length - 1]);
  },

  get nextElementSibling(): CrElement | null {
    return elementOrNull(elementSibling(this.__crNode, 1));
  },

  get previousElementSibling(): CrElement | null {
    return elementOrNull(elementSibling(this.__crNode, -1));
  },

  contains(other: unknown): boolean {
    return isInclusiveAncestor(this.__crNode, nodeOf(other));
  },

  matches(selector: string): boolean {
    return selectorMatches(parseSelector(selector), this.__crNode, this.__crNode);
  },

  closest(selector: string): CrElement | null {
    const parsed = parseSelector(selector);
    for (let node: CrDomNode | null = this.__crNode; node; node = node.parent) {
      if (selectorMatches(parsed, node, this.__crNode)) return elementFor(node);
    }

    return null;
  },

  querySelector(selector: string): CrElement | null {
    return queryIn(this.__crNode.children, selector, true, this.__crNode)[0] ?? null;
  },

  querySelectorAll(selector: string): CrElement[] {
    return queryIn(this.__crNode.children, selector, false, this.__crNode);
  },

  getElementsByClassName(names: string): CrElement[] {
    const wanted = String(names).split(/\s+/).filter(Boolean);
    if (wanted.length === 0) return [];

    const withAll = (node: CrInstance): boolean => hasClasses(node, wanted);

    return findElements(this.__crNode.children, withAll, false).map(elementFor);
  },

  appendChild<T>(child: T): T {
    ignoredTreeWrite("appendChild");

    return child;
  },

  removeChild<T>(child: T): T {
    ignoredTreeWrite("removeChild");

    return child;
  },

  remove(): void {
    ignoredTreeWrite("remove");
  },
};

export default function installTreeMembers(prototype: object): void {
  defineMembers(prototype, treeMembers);
}
