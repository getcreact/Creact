import {CrBoundedCache} from "../bounded-cache.js";
import {classSetOf} from "./class-list.js";
import {contextRulesOfClass} from "./context-matcher.js";
import {isCustomPropertyName} from "./custom-property.js";
import {allStyleTables, elementVarNames} from "./style-tables.js";
import type {CrStyleObject, CrStyleTable} from "./types.js";
import {VARIANT_CASCADE} from "./variant-cascade.js";
import {containsVarCall, varNamesIn} from "./vars.js";

const USAGE_CACHE_LIMIT = 1024;

const usage = new CrBoundedCache<boolean>(USAGE_CACHE_LIMIT);

export function clearVarUsage(): void {
  usage.clear();
}

export function readsDefinedVar(value: unknown, defined: ReadonlySet<string>): boolean {
  if (typeof value !== "string" || !containsVarCall(value)) return false;

  return varNamesIn(value).some((name) => defined.has(name));
}

function entryUsesElementVars(entry: CrStyleObject | undefined, defined: ReadonlySet<string>): boolean {
  for (const key in entry) {
    if (isCustomPropertyName(key) || readsDefinedVar(entry[key], defined)) return true;
  }

  return false;
}

function classEntries(table: CrStyleTable, cls: string): (CrStyleObject | undefined)[] {
  return [table[cls], ...VARIANT_CASCADE.map((state) => table[`${cls}:${state}`]), ...contextRulesOfClass(table, cls).map((rule) => rule.entry)];
}

function computeUsage(key: string, defined: ReadonlySet<string>): boolean {
  const tables = allStyleTables();
  for (const cls of classSetOf(key)) {
    for (const table of tables) {
      if (classEntries(table, cls).some((entry) => entryUsesElementVars(entry, defined))) {
        return true;
      }
    }
  }

  return false;
}

export function classesUseElementVars(key: string): boolean {
  const defined = elementVarNames().defined;
  if (defined.size === 0 || key.length === 0) return false;

  return usage.getOrCreate(key, () => computeUsage(key, defined));
}
