import {PRIMITIVE_TYPE_NAMES, type PrimitiveTypeName} from "../../reconciler/wire/opcodes.js";
import type {CrDomDocument} from "../types.js";
import type {CrWebNode} from "./types.js";

const TAG_FOR_TYPE: Readonly<Record<PrimitiveTypeName, string>> = {
  box: "div",
  text: "div",
  image: "img",
  nineslice: "div",
  sprite: "div",
  textinput: "input",
  svg: "div",
};

const KNOWN_TYPES: ReadonlySet<string> = new Set<string>(PRIMITIVE_TYPE_NAMES);

export const HANDLE_ATTRIBUTE = "data-cr";

export function primitiveType(type: string): PrimitiveTypeName {
  if (KNOWN_TYPES.has(type)) return type as PrimitiveTypeName;

  console.warn(`creact/web: unknown primitive type "${type}", rendering as box`);

  return "box";
}

export function parseProps(json: string, operation: string): Record<string, unknown> | null {
  try {
    return JSON.parse(json) as Record<string, unknown>;
  } catch (error) {
    console.error(`creact/web: bad props JSON on ${operation}`, error, json);

    return null;
  }
}

export function createNode(document: CrDomDocument, handle: number, type: PrimitiveTypeName, props: Record<string, unknown>): CrWebNode {
  const multiline = type === "textinput" && props.multiline === true;
  const element = document.createElement(multiline ? "textarea" : TAG_FOR_TYPE[type]);
  element.className = `cr-node cr-${type}`;
  element.setAttribute(HANDLE_ATTRIBUTE, String(handle));
  if (type === "textinput" && !multiline && !props.type) element.setAttribute("type", "text");

  return {handle, type, element, props, css: {}, attrs: {}, text: null, parent: null, children: []};
}

export function detachFromParent(node: CrWebNode): void {
  if (node.parent) {
    const siblings = node.parent.children;
    const index = siblings.indexOf(node);
    if (index >= 0) siblings.splice(index, 1);

    node.parent = null;
  }

  node.element.parentNode?.removeChild(node.element);
}
