import {classSetOf} from "./class-list.js";
import {allStyleTables} from "./style-tables.js";
import type {CrContextCondition, CrContextRule, CrStyleObject, CrStyleTable, CrVariantState} from "./types.js";
import {uaStyleTable} from "./ua-styles.js";
import {VARIANT_CASCADE} from "./variant-cascade.js";

interface CrContextIndex {
  readonly size: number;
  readonly byClass: ReadonlyMap<string, readonly CrContextRule[]>;
  readonly byTag: ReadonlyMap<string, readonly CrContextRule[]>;
  readonly byAttr: ReadonlyMap<string, readonly CrContextRule[]>;
  readonly any: readonly CrContextRule[];
}

export const ANY_ANCHOR = "*";

const EMPTY_INDEX: CrContextIndex = makeIndex(new Map(), new Map(), new Map(), []);

const indexes = new WeakMap<CrStyleTable, CrContextIndex>();

let nextRuleId = 1;

function makeIndex(byClass: Map<string, CrContextRule[]>, byTag: Map<string, CrContextRule[]>, byAttr: Map<string, CrContextRule[]>, any: CrContextRule[]): CrContextIndex {
  const size = byClass.size + byTag.size + byAttr.size + any.length;

  return {size, byClass, byTag, byAttr, any};
}

function isContextCondition(value: unknown): value is CrContextCondition {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

function splitTarget(target: string): [string, CrVariantState | null] {
  for (const state of VARIANT_CASCADE) {
    const suffix = `:${state}`;
    if (target.length > suffix.length && target.endsWith(suffix)) {
      return [target.slice(0, -suffix.length), state];
    }
  }

  return [target, null];
}

function contextRuleOf(entry: CrStyleObject): CrContextRule | null {
  const target = entry._target;
  const when = entry._when;
  if (typeof target !== "string" || !isContextCondition(when)) return null;

  const [className, state] = splitTarget(target);

  return {id: nextRuleId++, className, state, when, entry};
}

function push(map: Map<string, CrContextRule[]>, key: string, rule: CrContextRule): void {
  const rules = map.get(key);
  if (rules) rules.push(rule);
  else map.set(key, [rule]);
}

export function anchorAttrOf(rule: CrContextRule): string | undefined {
  return rule.when.is?.attrs?.[0]?.[0];
}

function buildIndex(table: CrStyleTable): CrContextIndex {
  const byClass = new Map<string, CrContextRule[]>();
  const byTag = new Map<string, CrContextRule[]>();
  const byAttr = new Map<string, CrContextRule[]>();
  const any: CrContextRule[] = [];
  for (const key in table) {
    const rule = contextRuleOf(table[key]);
    if (!rule) continue;

    const tag = rule.when.is?.tag;
    const attr = anchorAttrOf(rule);
    if (rule.className !== ANY_ANCHOR) push(byClass, rule.className, rule);
    else if (tag !== undefined) push(byTag, tag, rule);
    else if (attr !== undefined) push(byAttr, attr, rule);
    else any.push(rule);
  }

  const index = makeIndex(byClass, byTag, byAttr, any);

  return index.size > 0 ? index : EMPTY_INDEX;
}

export function contextRulesIn(table: CrStyleTable): CrContextIndex {
  let index = indexes.get(table);
  if (index === undefined) {
    index = buildIndex(table);
    indexes.set(table, index);
  }

  return index;
}

export function allRuleTables(): CrStyleTable[] {
  return [uaStyleTable(), ...allStyleTables()];
}

export function rulesTargeting(key: string, tag: string | undefined): CrContextRule[] {
  const classes = classSetOf(key);
  const out: CrContextRule[] = [];
  for (const table of allRuleTables()) {
    const {byClass, byTag, byAttr, any} = contextRulesIn(table);
    for (const cls of classes) out.push(...(byClass.get(cls) ?? []));
    if (tag !== undefined) out.push(...(byTag.get(tag) ?? []));
    for (const rules of byAttr.values()) out.push(...rules);
    out.push(...any);
  }

  return out;
}
