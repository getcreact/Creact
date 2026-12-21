import type {CrAnyFn} from "../types.js";
import type {CrInspectKey} from "./types.js";

const ARRAY_INDEX = /^(0|[1-9][0-9]*)$/;

export function hasOwn(target: object, key: CrInspectKey | number): boolean {
  return Object.prototype.hasOwnProperty.call(target, key);
}

function isEnumerable(target: object, key: CrInspectKey): boolean {
  return Object.prototype.propertyIsEnumerable.call(target, key);
}

export function isArrayIndex(key: string): boolean {
  return ARRAY_INDEX.test(key) && Number(key) < 2 ** 32 - 1;
}

function propertyNames(value: object, showHidden: boolean): string[] {
  return showHidden ? Object.getOwnPropertyNames(value) : Object.keys(value);
}

function withSymbols(value: object, showHidden: boolean, names: CrInspectKey[]): CrInspectKey[] {
  const symbols = Object.getOwnPropertySymbols(value);

  return names.concat(showHidden ? symbols : symbols.filter((s) => isEnumerable(value, s)));
}

export function ownKeys(value: object, showHidden: boolean): CrInspectKey[] {
  return withSymbols(value, showHidden, propertyNames(value, showHidden));
}

export function nonIndexKeys(value: object, showHidden: boolean): CrInspectKey[] {
  const names = propertyNames(value, showHidden).filter((k) => !isArrayIndex(k));

  return withSymbols(value, showHidden, names);
}

function isInstance(value: object, ctor: CrAnyFn): boolean {
  try {
    return value instanceof ctor;
  } catch {
    return false;
  }
}

export function constructorName(value: object): string | null {
  let target: object | null = value;
  let firstProto: object | null | undefined;
  while (target !== null) {
    const ctor: unknown = Object.getOwnPropertyDescriptor(target, "constructor")?.value;
    if (typeof ctor === "function" && ctor.name !== "" && isInstance(value, ctor as CrAnyFn)) {
      return String(ctor.name);
    }
    target = Object.getPrototypeOf(target) as object | null;
    if (firstProto === undefined) firstProto = target;
  }
  if (firstProto === null || firstProto === undefined) return null;
  const protoName = constructorName(firstProto);
  if (protoName !== null) return `Object <${protoName}>`;
  const protoEmpty = ownKeys(firstProto, false).length === 0;

  return `Object <[Object: null prototype]${protoEmpty ? " {}" : ""}>`;
}

export function stringTag(value: object, showHidden: boolean): string {
  let tag: unknown;
  try {
    tag = (value as Record<symbol, unknown>)[Symbol.toStringTag];
  } catch {
    return "";
  }
  if (typeof tag !== "string") return "";
  const listed = showHidden ? hasOwn(value, Symbol.toStringTag) : isEnumerable(value, Symbol.toStringTag);

  return tag !== "" && listed ? "" : tag;
}

export function typePrefix(ctorName: string | null, tag: string, fallback: string, size = ""): string {
  if (ctorName === null) {
    const tagged = tag !== "" && fallback !== tag ? ` [${tag}]` : "";

    return `[${fallback}${size}: null prototype]${tagged} `;
  }

  return tag !== "" && ctorName !== tag ? `${ctorName}${size} [${tag}] ` : `${ctorName}${size} `;
}
