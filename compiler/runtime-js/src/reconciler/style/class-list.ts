import {CrBoundedCache} from "../bounded-cache.js";

export type CrClassName = string | readonly unknown[];

const CLASS_SET_CACHE_LIMIT = 1024;

const EMPTY_CLASS_SET: ReadonlySet<string> = new Set();

const classSets = new CrBoundedCache<ReadonlySet<string>>(CLASS_SET_CACHE_LIMIT);

export function classKey(className: CrClassName): string {
  return typeof className === "string" ? className : className.filter(Boolean).join(" ");
}

export function classList(key: string): string[] {
  return key.split(/\s+/).filter(Boolean);
}

export function isClassName(value: unknown): value is CrClassName {
  return typeof value === "string" || Array.isArray(value);
}

export function classKeyOf(value: unknown): string {
  return isClassName(value) ? classKey(value) : "";
}

function parseClassSet(key: string): ReadonlySet<string> {
  return new Set(classList(key));
}

export function classSetOf(key: string): ReadonlySet<string> {
  if (key.length === 0) return EMPTY_CLASS_SET;

  return classSets.getOrCreate(key, parseClassSet);
}
