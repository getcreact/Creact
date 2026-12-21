import type {CrNodeLayoutBox} from "../native-api/types.js";
import type {CrElement} from "./element.js";
import {layerAction} from "./element-layer.js";
import {type CrAxis, clientSize, layoutBoxOf, offsetWithin, scrollSize} from "./geometry.js";
import {handleOf} from "./handle.js";
import {requireOwnNode} from "./own-node.js";
import {propsOf} from "./tree.js";

type CrMemberGetter = (element: CrElement) => unknown;

const ALIASES: Readonly<Record<string, string>> = {
  nodeName: "tagName",
  innerText: "textContent",
  parentNode: "parentElement",
  childNodes: "children",
  firstChild: "firstElementChild",
  lastChild: "lastElementChild",
  nextSibling: "nextElementSibling",
  previousSibling: "previousElementSibling",
  webkitMatchesSelector: "matches",
  getElementsByTagName: "querySelectorAll",
  scroll: "scrollTo",
};

const LAYER_METHODS = {
  showModal: "dialog",
  show: "dialog",
  close: "dialog",
  requestClose: "dialog",
  submit: "form",
  reset: "form",
} as const;

function stringProp(name: string): CrMemberGetter {
  return (element) => {
    const value = propsOf(element.__crNode)[name];

    return typeof value === "string" ? value : "";
  };
}

function booleanProp(name: string): CrMemberGetter {
  return (element) => !!propsOf(element.__crNode)[name];
}

function boxOf(element: CrElement): CrNodeLayoutBox | null {
  return layoutBoxOf(handleOf(element));
}

function offsetOf(element: CrElement, axis: CrAxis): number {
  const parent = element.offsetParent;

  return offsetWithin(handleOf(element), parent ? handleOf(parent) : null, axis);
}

const GETTERS: Readonly<Record<string, CrMemberGetter>> = {
  id: stringProp("id"),
  title: stringProp("title"),
  name: stringProp("name"),
  placeholder: stringProp("placeholder"),
  disabled: booleanProp("disabled"),
  multiple: booleanProp("multiple"),
  readOnly: booleanProp("readOnly"),
  offsetWidth: (element) => Math.round(boxOf(element)?.w ?? 0),
  offsetHeight: (element) => Math.round(boxOf(element)?.h ?? 0),
  offsetLeft: (element) => offsetOf(element, "x"),
  offsetTop: (element) => offsetOf(element, "y"),
  clientWidth: (element) => clientSize(handleOf(element), "x"),
  clientHeight: (element) => clientSize(handleOf(element), "y"),
  clientLeft: (element) => Math.round(boxOf(element)?.bl ?? 0),
  clientTop: (element) => Math.round(boxOf(element)?.bt ?? 0),
  scrollWidth: (element) => scrollSize(handleOf(element), "x"),
  scrollHeight: (element) => scrollSize(handleOf(element), "y"),
};

function defineMember(prototype: object, name: string, descriptor: PropertyDescriptor): void {
  Object.defineProperty(prototype, name, {configurable: true, ...descriptor});
}

function defineAliases(prototype: object): void {
  for (const [alias, target] of Object.entries(ALIASES)) {
    const descriptor = Object.getOwnPropertyDescriptor(prototype, target);
    if (descriptor) defineMember(prototype, alias, descriptor);
  }
}

function defineGetters(prototype: object): void {
  for (const [name, read] of Object.entries(GETTERS)) {
    defineMember(prototype, name, {
      get(this: CrElement) {
        return read(this);
      },
    });
  }
}

function defineLayerMethods(prototype: object): void {
  for (const [name, tag] of Object.entries(LAYER_METHODS) as [keyof typeof LAYER_METHODS, string][]) {
    defineMember(prototype, name, {
      writable: true,
      value(this: CrElement, returnValue?: string): void {
        const node = requireOwnNode(this, tag, name);
        layerAction(name)?.(node, returnValue);
      },
    });
  }
}

export default function installElementMembers(prototype: object): void {
  defineAliases(prototype);
  defineGetters(prototype);
  defineLayerMethods(prototype);
}
