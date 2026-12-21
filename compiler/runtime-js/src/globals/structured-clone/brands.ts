import type {CrAnyFn} from "../types.js";
import {BOXED, BUILTIN, brand, NO_BRAND} from "../webidl/brand.js";
import {cloneBuffer, isArrayBuffer} from "./buffers.js";
import type {Cloner} from "./cloner.js";

interface Brand {
  readonly tag: string;
  readonly globalConstructor: unknown;
  readonly is: (value: object) => boolean;
  readonly copy?: (cloner: Cloner, value: object) => unknown;
}

const host = globalThis as {
  WeakRef?: {prototype: {deref: unknown}};
  FinalizationRegistry?: {prototype: {unregister: unknown}};
};

function builtinBrand(tag: string, is: Brand["is"], copy?: Brand["copy"]): Brand {
  return {tag, globalConstructor: (globalThis as Record<string, unknown>)[tag], is, copy};
}

function brandedBy(check: CrAnyFn | undefined, argument?: unknown): Brand["is"] {
  return (value) => brand(check, value, argument) !== NO_BRAND;
}

function boxedBrand(tag: string, unbox: CrAnyFn): Brand {
  const copy: Brand["copy"] = tag === "Symbol" ? undefined : (_, value) => Object(unbox.call(value));

  return builtinBrand(tag, brandedBy(unbox), copy);
}

const BRANDS: readonly Brand[] = [
  ...BOXED.map(([tag, unbox]) => boxedBrand(tag, unbox)),
  builtinBrand("Date", brandedBy(BUILTIN.dateTime), (_, value) => new Date(BUILTIN.dateTime.call(value) as number)),
  builtinBrand(
    "RegExp",
    (value) => typeof brand(BUILTIN.regexpGlobal, value) === "boolean",
    (_, value) => new RegExp((value as RegExp).source, (value as RegExp).flags),
  ),
  builtinBrand("ArrayBuffer", isArrayBuffer, (_, value) => cloneBuffer(value as ArrayBuffer)),
  builtinBrand("Map", brandedBy(BUILTIN.mapSize), (cloner, value) => cloner.cloneMap(value as Map<unknown, unknown>)),
  builtinBrand("Set", brandedBy(BUILTIN.setSize), (cloner, value) => cloner.cloneSet(value as Set<unknown>)),
  builtinBrand("WeakMap", brandedBy(BUILTIN.weakMapHas, {})),
  builtinBrand("WeakSet", brandedBy(BUILTIN.weakSetHas, {})),
  builtinBrand("Promise", (value) => value instanceof Promise),
  builtinBrand("WeakRef", brandedBy(host.WeakRef?.prototype.deref as CrAnyFn | undefined)),
  builtinBrand("FinalizationRegistry", brandedBy(host.FinalizationRegistry?.prototype.unregister as CrAnyFn | undefined, {})),
];

function matchesBrand(candidate: Brand, value: object, tag: string): boolean {
  const sameKind = candidate.tag === tag || (typeof candidate.globalConstructor === "function" && value instanceof (candidate.globalConstructor as new () => object));

  return sameKind && candidate.is(value);
}

export function brandOf(value: object): Brand | undefined {
  const tag = Object.prototype.toString.call(value).slice(8, -1);

  return BRANDS.find((candidate) => matchesBrand(candidate, value, tag));
}
