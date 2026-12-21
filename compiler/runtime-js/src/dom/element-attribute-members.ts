import {attrValue} from "../reconciler/style/element-attrs.js";
import {attributeNamesOf, CrClassList, classTokens, datasetOf, ignoredAttributeWrite, styleProxy} from "./attributes.js";
import type {CrElement} from "./element.js";
import {defineMembers} from "./member-definition.js";
import {isRoot, propsOf} from "./tree.js";

const attributeMembers: ThisType<CrElement> = {
  get className(): string {
    return classTokens(propsOf(this.__crNode)).join(" ");
  },

  get classList(): CrClassList {
    return new CrClassList(() => classTokens(propsOf(this.__crNode)));
  },

  get dataset(): Record<string, string> {
    return datasetOf(this.__crNode, propsOf(this.__crNode));
  },

  get style(): Record<string, unknown> {
    return styleProxy;
  },

  getAttribute(name: string): string | null {
    if (isRoot(this.__crNode)) return null;

    return attrValue(this.__crNode, String(name).toLowerCase());
  },

  hasAttribute(name: string): boolean {
    return this.getAttribute(name) !== null;
  },

  getAttributeNames(): string[] {
    return attributeNamesOf(this.__crNode, propsOf(this.__crNode));
  },

  setAttribute(name: string, _value: string): void {
    ignoredAttributeWrite("setAttribute", name);
  },

  removeAttribute(name: string): void {
    ignoredAttributeWrite("removeAttribute", name);
  },

  toggleAttribute(name: string): boolean {
    ignoredAttributeWrite("toggleAttribute", name);

    return this.hasAttribute(name);
  },
};

export default function installAttributeMembers(prototype: object): void {
  defineMembers(prototype, attributeMembers);
}
