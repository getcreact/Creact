import {buildPropsForHost} from "./style/element-style.js";
import type {CrStyleNode, CrVariantFlags} from "./style/types.js";
import {isSvgRootAttribute} from "./svg/vector-host.js";
import type {CrPrimitiveType} from "./types.js";

type CrTextChild = string | number | boolean | null | undefined;

function isTextChild(child: unknown): child is CrTextChild {
  const type = typeof child;

  return child == null || type === "string" || type === "number" || type === "boolean";
}

export function canCollapseTextChildren(children: unknown): boolean {
  return isTextChild(children) || (Array.isArray(children) && children.every(isTextChild));
}

function isTextValue(child: unknown): child is string | number {
  return typeof child === "string" || typeof child === "number";
}

function textOf(child: CrTextChild): string {
  return isTextValue(child) ? String(child) : "";
}

function rendersText(children: unknown): boolean {
  return Array.isArray(children) ? children.some(isTextValue) : isTextValue(children);
}

function joinTextChildren(children: readonly CrTextChild[]): string {
  let text = "";
  for (let i = 0; i < children.length; i++) text += textOf(children[i]);

  return text;
}

function flattenTextChildren(children: unknown): string {
  if (Array.isArray(children)) return joinTextChildren(children);

  return isTextChild(children) ? textOf(children) : "";
}

export function ownTextOf(props: Record<string, unknown>): string {
  if (!canCollapseTextChildren(props.children)) return "";
  if (rendersText(props.children)) return flattenTextChildren(props.children);

  return typeof props.text === "string" ? props.text : "";
}

function withoutSvgAttributes(out: Record<string, unknown>, props: Record<string, unknown>): Record<string, unknown> {
  for (const key in props) {
    if (isSvgRootAttribute(key)) delete out[key];
  }

  return out;
}

function collapsesTextChildren(type: CrPrimitiveType): boolean {
  return type === "text" || type === "textinput";
}

export function hostPropsForNode(
  type: CrPrimitiveType,
  props: Record<string, unknown>,
  kind: "element" | "text",
  state?: CrVariantFlags,
  node: CrStyleNode | null = null,
): Record<string, unknown> {
  const out = kind === "text" ? {} : buildPropsForHost(props, state, node, type);
  if (type === "svg") return withoutSvgAttributes(out, props);
  if (!collapsesTextChildren(type) || !canCollapseTextChildren(props.children)) return out;

  if (type === "text" && rendersText(props.children)) out.text = flattenTextChildren(props.children);

  if (type === "textinput" && out.value === undefined && out.text === undefined) {
    const collapsed = flattenTextChildren(props.children);
    if (collapsed.length > 0) out.value = collapsed;
  }

  return out;
}

function ownValue(props: Record<string, unknown>, key: string): unknown {
  return Object.prototype.hasOwnProperty.call(props, key) ? props[key] : undefined;
}

export function shallowDiff(previous: Record<string, unknown>, next: Record<string, unknown>): Record<string, unknown> | null {
  let out: Record<string, unknown> | null = null;
  for (const key in next) {
    const value = next[key];
    if (value !== undefined && !Object.is(ownValue(previous, key), value)) {
      out ??= {};
      out[key] = value;
    }
  }
  for (const key in previous) {
    if (previous[key] !== undefined && ownValue(next, key) === undefined) {
      out ??= {};
      out[key] = null;
    }
  }

  return out;
}
