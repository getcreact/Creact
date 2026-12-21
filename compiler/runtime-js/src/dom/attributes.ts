import {attrValue} from "../reconciler/style/element-attrs.js";
import {classKeyOf, classList} from "../reconciler/style/class-list.js";
import type {CrDomNode} from "./tree.js";
import {warnOnce} from "./warn.js";

type CrProps = Readonly<Record<string, unknown>>;

export function classTokens(props: CrProps): string[] {
  return classList(classKeyOf(props.className));
}

function ignoredClassListWrite(method: string): void {
  warnOnce(`element.classList.${method}() is ignored: className is owned by React, render it instead`);
}

export class CrClassList {
  constructor(private readonly read: () => string[]) {}

  get length(): number {
    return this.read().length;
  }

  get value(): string {
    return this.read().join(" ");
  }

  item(index: number): string | null {
    return this.read()[index] ?? null;
  }

  contains(token: string): boolean {
    return this.read().includes(token);
  }

  forEach(cb: (token: string, index: number) => void): void {
    this.read().forEach(cb);
  }

  toString(): string {
    return this.value;
  }

  [Symbol.iterator](): Iterator<string> {
    return this.read()[Symbol.iterator]();
  }

  add(..._tokens: string[]): void {
    ignoredClassListWrite("add");
  }

  remove(..._tokens: string[]): void {
    ignoredClassListWrite("remove");
  }

  toggle(_token: string, _force?: boolean): boolean {
    ignoredClassListWrite("toggle");

    return false;
  }
}

const STYLE_PROXY_TARGET: Record<string, unknown> = {};

function ignoredStyleWrite(): void {
  warnOnce("element.style writes are ignored on native: render the style instead");
}

export const styleProxy: Record<string, unknown> =
  typeof Proxy === "function"
    ? new Proxy(STYLE_PROXY_TARGET, {
        get: (_t, key) => {
          if (key === "setProperty" || key === "removeProperty") return ignoredStyleWrite;

          if (key === "getPropertyValue") return () => "";

          return typeof key === "string" ? "" : undefined;
        },
        set: (_t, key) => {
          warnOnce(`element.style.${String(key)} = ... is ignored on native: render the style instead`);

          return true;
        },
      })
    : STYLE_PROXY_TARGET;

function camelData(name: string): string {
  return name.slice(5).replace(/-([a-z])/g, (_m, ch: string) => ch.toUpperCase());
}

export function datasetOf(node: CrDomNode, props: CrProps): Record<string, string> {
  const out: Record<string, string> = {};
  for (const key in props) {
    if (!key.startsWith("data-")) continue;

    const value = attrValue(node, key);
    if (value !== null) out[camelData(key)] = value;
  }

  return out;
}

function attributeName(prop: string): string | null {
  if (prop === "children" || prop.startsWith("__cr") || /^on[A-Z]/.test(prop)) return null;

  return prop === "className" ? "class" : prop === "htmlFor" ? "for" : prop;
}

export function attributeNamesOf(node: CrDomNode, props: CrProps): string[] {
  const out: string[] = [];
  for (const key in props) {
    const name = attributeName(key);
    if (name !== null && attrValue(node, name) !== null) out.push(name);
  }

  return out;
}

export function ignoredAttributeWrite(method: string, name: string): void {
  warnOnce(`element.${method}('${name}') is ignored: attributes are owned by React, render them instead`);
}
