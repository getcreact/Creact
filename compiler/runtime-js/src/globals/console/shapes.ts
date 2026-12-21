import type {CrAnyFn} from "../types.js";
import {formatError} from "./error.js";
import {formatNumber, formatPrimitive} from "./primitives.js";
import {BOXED, BUILTIN, brand, NO_BRAND} from "../webidl/brand.js";
import type {CrEntries, CrInspectContext, CrInspectKey, CrShape} from "./types.js";
import {typePrefix, hasOwn, nonIndexKeys, ownKeys} from "./reflect.js";

const NONE: CrEntries = {kind: "none"};
const WEAK: CrEntries = {kind: "weak"};
const FUNCTION_KINDS: ReadonlySet<string> = new Set(["AsyncFunction", "GeneratorFunction", "AsyncGeneratorFunction"]);

function braced(keys: CrInspectKey[], prefix: string, entries = NONE): CrShape {
  return {keys, base: "", braces: [`${prefix}{`, "}"], entries};
}

function bracketed(keys: CrInspectKey[], prefix: string, entries: CrEntries): CrShape {
  return {keys, base: "", braces: [`${prefix}[`, "]"], entries};
}

function objectShape(keys: CrInspectKey[], prefix: string): CrShape | string {
  return keys.length === 0 ? `${prefix}{}` : braced(keys, prefix);
}

function based(keys: CrInspectKey[], base: string): CrShape | string {
  return keys.length === 0 ? base : {keys, base, braces: ["{", "}"], entries: NONE};
}

function objectTag(value: object): string {
  return Object.prototype.toString.call(value);
}

export function iterableShape(context: CrInspectContext, value: object, ctorName: string | null, tag: string): CrShape | string | null {
  if (Array.isArray(value)) {
    const prefix = ctorName !== "Array" || tag !== "" ? typePrefix(ctorName, tag, "Array", `(${value.length})`) : "";
    const keys = nonIndexKeys(value, context.showHidden);
    if (value.length === 0 && keys.length === 0) return `${prefix}[]`;

    return bracketed(keys, prefix, {kind: "array", value});
  }
  const setSize = brand(BUILTIN.setSize, value);
  if (typeof setSize === "number") return collectionShape(context, value, ctorName, tag, "set", setSize);
  const mapSize = brand(BUILTIN.mapSize, value);
  if (typeof mapSize === "number") return collectionShape(context, value, ctorName, tag, "map", mapSize);
  const typedName = brand(BUILTIN.typedTag, value);
  if (typeof typedName !== "string") return null;
  const length = brand(BUILTIN.typedLength, value) as number;
  const prefix = typePrefix(ctorName, tag, typedName, `(${length})`);
  const keys = nonIndexKeys(value, context.showHidden);
  if (length === 0 && keys.length === 0 && !context.showHidden) return `${prefix}[]`;
  const typed = value as ArrayLike<number | bigint>;

  return bracketed(keys, prefix, {kind: "typedArray", value: typed, length});
}

function collectionShape(context: CrInspectContext, value: object, ctorName: string | null, tag: string, kind: "set" | "map", size: number): CrShape | string {
  const prefix = typePrefix(ctorName, tag, kind === "set" ? "Set" : "Map", `(${size})`);
  const keys = ownKeys(value, context.showHidden);
  if (size === 0 && keys.length === 0) return `${prefix}{}`;

  return braced(keys, prefix, {kind, value, size});
}

export function plainShape(context: CrInspectContext, value: object, ctorName: string | null, tag: string, recurseTimes: number, typedArray: boolean): CrShape | string {
  const keys = ownKeys(value, context.showHidden);
  if (typeof value === "function") return based(keys, functionBase(value as CrAnyFn, ctorName, tag));
  if (ctorName === "Object") {
    const isArguments = objectTag(value) === "[object Arguments]";
    const prefix = isArguments ? "[Arguments] " : tag !== "" ? typePrefix(ctorName, tag, "Object") : "";

    return objectShape(keys, prefix);
  }
  if (typeof brand(BUILTIN.regexpGlobal, value) === "boolean") {
    const regexp = ctorName !== null ? value : new RegExp(value as RegExp);
    const prefix = typePrefix(ctorName, tag, "RegExp");
    const base = (prefix !== "RegExp " ? prefix : "") + RegExp.prototype.toString.call(regexp);

    return recurseTimes > context.depth ? base : based(keys, base);
  }
  const time = brand(BUILTIN.dateTime, value);
  if (typeof time === "number") {
    const prefix = typePrefix(ctorName, tag, "Date");
    const text = Number.isNaN(time) ? "Invalid Date" : Date.prototype.toISOString.call(value);

    return based(keys, (prefix !== "Date " ? prefix : "") + text);
  }
  if (value instanceof Error || objectTag(value) === "[object Error]") {
    return based(keys, formatError(context, value as Error, ctorName, tag, keys));
  }

  return bufferLikeShape(value, ctorName, tag, typedArray, keys) ?? otherShape(value, ctorName, tag, keys);
}

function bufferLikeShape(value: object, ctorName: string | null, tag: string, typedArray: boolean, keys: CrInspectKey[]): CrShape | string | null {
  const plainLength = brand(BUILTIN.bufferLength, value);
  const shared = typeof plainLength !== "number";
  const byteLength = shared ? brand(BUILTIN.sharedBufferLength, value) : plainLength;
  if (typeof byteLength === "number") {
    const prefix = typePrefix(ctorName, tag, shared ? "SharedArrayBuffer" : "ArrayBuffer");
    if (typedArray && keys.length === 0) return `${prefix}{ byteLength: ${formatNumber(byteLength)} }`;
    keys.unshift("byteLength");

    return braced(keys, prefix, typedArray ? NONE : {kind: "arrayBuffer", value: value as ArrayBuffer});
  }
  if (typeof brand(BUILTIN.viewLength, value) !== "number") return null;
  keys.unshift("byteLength", "byteOffset", "buffer");

  return braced(keys, typePrefix(ctorName, tag, "DataView"));
}

function otherShape(value: object, ctorName: string | null, tag: string, keys: CrInspectKey[]): CrShape | string {
  if (value instanceof Promise || objectTag(value) === "[object Promise]") {
    return objectShape(keys, typePrefix(ctorName, tag, "Promise"));
  }
  const weakSet = brand(BUILTIN.weakSetHas, value, {}) !== NO_BRAND;
  if (weakSet || brand(BUILTIN.weakMapHas, value, {}) !== NO_BRAND) {
    return braced(keys, typePrefix(ctorName, tag, weakSet ? "WeakSet" : "WeakMap"), WEAK);
  }
  const boxed = boxedBase(value, ctorName, tag, keys);
  if (boxed !== undefined) return based(keys, boxed);

  return objectShape(keys, typePrefix(ctorName, tag, "Object"));
}

function boxedBase(value: object, ctorName: string | null, tag: string, keys: CrInspectKey[]): string | undefined {
  for (const [type, unbox] of BOXED) {
    const primitive = brand(unbox, value);
    if (primitive === NO_BRAND) continue;
    if (type === "String") keys.splice(0, (primitive as string).length);
    let base = `[${type}`;
    if (type !== ctorName) base += ctorName === null ? " (null prototype)" : ` (${ctorName})`;
    base += `: ${formatPrimitive({indentation: 0, breakLength: Infinity}, primitive)}]`;
    if (tag !== "" && tag !== ctorName) base += ` [${tag}]`;

    return base;
  }

  return undefined;
}

function functionSource(callable: CrAnyFn): string {
  try {
    return Function.prototype.toString.call(callable);
  } catch {
    return "";
  }
}

function functionBase(callable: CrAnyFn, ctorName: string | null, tag: string): string {
  const source = functionSource(callable);
  if (/^class[\s{]/.test(source) && source.endsWith("}")) return classBase(callable, ctorName, tag);
  const type = ctorName !== null && FUNCTION_KINDS.has(ctorName) ? ctorName : "Function";
  let base = `[${type}`;
  if (ctorName === null) base += " (null prototype)";
  base += callable.name === "" ? " (anonymous)" : `: ${String(callable.name)}`;
  base += "]";
  if (ctorName !== type && ctorName !== null) base += ` ${ctorName}`;
  if (tag !== "" && ctorName !== tag) base += ` [${tag}]`;

  return base;
}

function classBase(callable: CrAnyFn, ctorName: string | null, tag: string): string {
  const name = (hasOwn(callable, "name") && callable.name) || "(anonymous)";
  let base = `class ${String(name)}`;
  if (ctorName !== "Function" && ctorName !== null) base += ` [${ctorName}]`;
  if (tag !== "" && ctorName !== tag) base += ` [${tag}]`;
  if (ctorName === null) {
    base += " extends [null prototype]";
  } else {
    const superName = (Object.getPrototypeOf(callable) as {name?: unknown}).name;
    if (superName) base += ` extends ${String(superName)}`;
  }

  return `[${base}]`;
}
