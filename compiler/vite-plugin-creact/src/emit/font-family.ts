import {asArray, asObject} from "../values/lcss.js";
import {CSS_WIDE_KEYWORDS} from "./css-wide-keywords.js";
import {dropUnrecognized} from "./support.js";
import type {CrEmitContext} from "../types.js";

const FONT_FAMILY_IDENT = /^-?[A-Za-z_][A-Za-z0-9_-]*$/;

const FONT_FAMILY_RESERVED: ReadonlySet<string> = new Set([...CSS_WIDE_KEYWORDS, "default"]);

const FONT_FAMILY_UNREPRESENTABLE = /[\\\x00\n\r\f]/;

const FONT_FAMILY_EDGE_WHITESPACE = /^[ \t\n\r]|[ \t\n\r]$/;

function isBareFamily(name: string): boolean {
  if (FONT_FAMILY_RESERVED.has(name.toLowerCase())) return false;

  const parts = name.split(" ");
  for (const part of parts) {
    if (!FONT_FAMILY_IDENT.test(part)) return false;
  }

  return true;
}

function isRepresentableFamily(name: string): boolean {
  if (FONT_FAMILY_UNREPRESENTABLE.test(name)) return false;

  if (FONT_FAMILY_EDGE_WHITESPACE.test(name)) return false;

  if (name.includes('"') && name.includes("'")) return false;

  return true;
}

function quoteFamily(name: string): string {
  if (isBareFamily(name)) return name;

  if (name.includes('"')) return `'${name}'`;

  return `"${name}"`;
}

function familyName(entry: unknown): string | null {
  if (typeof entry === "string") return entry;

  const node = asObject(entry);
  if (node && typeof node.value === "string") {
    return node.value;
  }

  return null;
}

export function emitFontFamily(context: CrEmitContext, _property: string, value: unknown): void {
  if (typeof value === "string") {
    context.out.fontFamily = value;

    return;
  }

  const entries = asArray(value);
  if (entries == null) {
    dropUnrecognized(context, "font-family");

    return;
  }

  const stack: string[] = [];
  for (const entry of entries) {
    const name = familyName(entry);
    if (name === null || name.length === 0) continue;

    if (!isRepresentableFamily(name)) {
      context.drop("unsupported-value", `font-family: ${JSON.stringify(name)}`);
      continue;
    }

    stack.push(quoteFamily(name));
  }

  if (stack.length > 0) context.out.fontFamily = stack.join(", ");
}
