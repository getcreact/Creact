import {isEventProp} from "../event-handlers.js";
import {isSvgRootAttribute, svgAttributeName, TEXT_CONTENT_TAGS} from "./attributes.js";
import {type CrVectorNode, VECTOR_TEXT_TAG} from "./types.js";

const SVG_NAMESPACE = "http://www.w3.org/2000/svg";

const SKIPPED_PROPS: ReadonlySet<string> = new Set(["children", "key", "ref", "style", "dangerouslySetInnerHTML", "suppressHydrationWarning"]);

const ATTRIBUTE_ESCAPE_TEST = /[&<>"]/;

const ATTRIBUTE_ESCAPE_RE = /[&<>"]/g;

const TEXT_ESCAPE_TEST = /[&<]/;

const TEXT_ESCAPE_RE = /[&<]/g;

const ENTITIES: Readonly<Record<string, string>> = {
  "&": "&amp;",
  "<": "&lt;",
  ">": "&gt;",
  '"': "&quot;",
};

type CrIncludeProp = (key: string, value: unknown) => boolean;

function entityFor(character: string): string {
  return ENTITIES[character] ?? character;
}

export function escapeSvgAttribute(value: string): string {
  return ATTRIBUTE_ESCAPE_TEST.test(value) ? value.replace(ATTRIBUTE_ESCAPE_RE, entityFor) : value;
}

function escapeSvgText(value: string): string {
  return TEXT_ESCAPE_TEST.test(value) ? value.replace(TEXT_ESCAPE_RE, entityFor) : value;
}

function attributeText(value: unknown): string | null {
  switch (typeof value) {
    case "string":
      return value;
    case "number":
      return Number.isFinite(value) ? String(value) : null;
    case "boolean":
      return String(value);
    default:
      return Array.isArray(value) ? value.join(" ") : null;
  }
}

function styleOf(props: Record<string, unknown>): Record<string, unknown> | null {
  const style = props.style;

  return style !== null && typeof style === "object" ? (style as Record<string, unknown>) : null;
}

function writeAttribute(out: string, key: string, value: unknown): string {
  const text = attributeText(value);
  if (text === null) return out;

  return `${out} ${svgAttributeName(key)}="${escapeSvgAttribute(text)}"`;
}

function writeAttributes(out: string, props: Record<string, unknown>, style: Record<string, unknown> | null, include: CrIncludeProp): string {
  let written = out;
  for (const key in props) {
    if (SKIPPED_PROPS.has(key) || isEventProp(key)) continue;
    if (style !== null && key in style) continue;

    const value = props[key];
    if (include(key, value)) written = writeAttribute(written, key, value);
  }

  if (style === null) return written;
  for (const key in style) {
    if (!key.startsWith("--")) written = writeAttribute(written, key, style[key]);
  }

  return written;
}

function includeAll(): boolean {
  return true;
}

function includeOnRoot(key: string, value: unknown): boolean {
  if (key === "width" || key === "height") return typeof value === "number";

  return isSvgRootAttribute(key);
}

function textContentOf(node: CrVectorNode): string {
  const own = node.props.children;
  if (typeof own === "string" || typeof own === "number") return String(own);

  let text = "";
  for (const child of node.children) {
    if (child.tag === VECTOR_TEXT_TAG && !child.hidden) text += child.text;
  }

  return text;
}

function hasElementChildren(node: CrVectorNode): boolean {
  for (const child of node.children) {
    if (child.tag !== VECTOR_TEXT_TAG && !child.hidden) return true;
  }

  return false;
}

function writeChildren(out: string, children: CrVectorNode[]): string {
  let written = out;
  for (const child of children) written = writeNode(written, child);

  return written;
}

function writeNode(out: string, node: CrVectorNode): string {
  if (node.hidden || node.tag === VECTOR_TEXT_TAG) return out;

  const open = writeAttributes(`${out}<${node.tag}`, node.props, styleOf(node.props), includeAll);
  const text = TEXT_CONTENT_TAGS.has(node.tag) ? textContentOf(node) : "";
  if (text === "" && !hasElementChildren(node)) return `${open}/>`;

  return `${writeChildren(`${open}>${escapeSvgText(text)}`, node.children)}</${node.tag}>`;
}

export function serializeSvg(props: Record<string, unknown>, children: CrVectorNode[]): string {
  const namespace = props.xmlns === undefined ? ` xmlns="${SVG_NAMESPACE}"` : "";
  const open = writeAttributes(`<svg${namespace}`, props, null, includeOnRoot);

  return `${writeChildren(`${open}>`, children)}</svg>`;
}
