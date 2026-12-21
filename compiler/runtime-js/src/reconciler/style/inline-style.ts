import expandInlineShorthand from "./inline-shorthand.js";
import type {CrStyleObject} from "./types.js";
import coerceCssValue from "./value-coercion.js";

let resolvedInlineStyles = new WeakMap<object, CrStyleObject>();

export function clearInlineStyles(): void {
  resolvedInlineStyles = new WeakMap();
}

export function resolveInlineStyleValues(style: CrStyleObject): CrStyleObject {
  const memo = resolvedInlineStyles.get(style);
  if (memo) return memo;

  const out = resolveInlineStyle(style);
  resolvedInlineStyles.set(style, out);

  return out;
}

function resolveInlineStyle(style: CrStyleObject): CrStyleObject {
  const out: CrStyleObject = {};
  for (const key in style) {
    const longhands = expandInlineShorthand(style, key, style[key]);
    if (longhands) Object.assign(out, longhands);
    else setResolved(out, key, style[key]);
  }

  return out;
}

function setResolved(out: CrStyleObject, key: string, value: unknown): void {
  const resolved = resolveInlineValue(key, value);
  if (resolved !== undefined) out[key] = resolved;
}

function resolveInlineValue(key: string, value: unknown): unknown {
  if (typeof value === "string") return coerceCssValue(key, value);

  if (typeof value === "number" || typeof value === "boolean") return value;

  return undefined;
}
