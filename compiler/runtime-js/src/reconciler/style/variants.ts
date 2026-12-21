import {CrBoundedCache} from "../bounded-cache.js";
import {classKey, classList, isClassName} from "./class-list.js";
import {classHasStateContextRule} from "./context-matcher.js";
import {allStyleTables} from "./style-tables.js";
import type {CrStyleTable} from "./types.js";
import {VARIANT_CASCADE} from "./variant-cascade.js";

const VARIANT_CACHE_LIMIT = 512;

const variantFlagCache = new CrBoundedCache<boolean>(VARIANT_CACHE_LIMIT);

export function clearVariantFlags(): void {
  variantFlagCache.clear();
}

function hasVariantRule(tables: CrStyleTable[], cls: string): boolean {
  const hasKey = (table: CrStyleTable) => VARIANT_CASCADE.some((variant) => Object.prototype.hasOwnProperty.call(table, `${cls}:${variant}`));

  return tables.some((table) => hasKey(table) || classHasStateContextRule(table, cls));
}

function classesHaveVariantRules(key: string): boolean {
  const tables = allStyleTables();

  return classList(key).some((cls) => hasVariantRule(tables, cls));
}

export function classNameHasVariants(className: unknown): boolean {
  if (!isClassName(className)) return false;

  const key = classKey(className);
  if (key.length === 0) return false;

  return variantFlagCache.getOrCreate(key, classesHaveVariantRules);
}
