import type {TokenOrValue} from "lightningcss";

import {parseColorText} from "../values/declaration-parser.js";
import {stringifyTokenList, trimWhitespaceTokens} from "../values/tokens.js";
import {expandVars, stringifyVarTokens} from "../values/var-expansion.js";
import {appendTo, emptyRecord, getOrInsert} from "../maps.js";
import type {CrVarTable} from "../types.js";
import {conditionAppliesIn, intersectRanges, isUnbounded, rangeKey, rangeWithin, UNBOUNDED} from "./conditions.js";
import type {CrRange} from "./types.js";
import {comparePriority} from "./priority.js";
import type {CrIsDeferredVar, CrVarItem, CrVarItems} from "./types.js";
import {varNamesIn} from "./var-items.js";

const MAX_REGIONS = 16;

const SINGLE_COLOR_FUNCTION = /^(rgba?|hsla?)\([^()]*\)$/;

function normalizedText(tokens: readonly unknown[] | null): string | null {
  const text = tokens == null ? null : stringifyTokenList(tokens);
  if (text == null || text.length === 0) return null;

  return SINGLE_COLOR_FUNCTION.test(text) ? (parseColorText(text) ?? text) : text;
}

function levelWinners(items: readonly CrVarItem[], region: CrRange): Map<string, CrVarItem> {
  const winners = new Map<string, CrVarItem>();
  for (const item of items) {
    if (!conditionAppliesIn(item.condition, region)) continue;

    const current = winners.get(item.name);
    if (!current || comparePriority(current.priority, item.priority) <= 0) {
      winners.set(item.name, item);
    }
  }

  return winners;
}

export class CrVarResolver {
  private readonly maps = new Map<string, CrVarTable>();

  private readonly globalByName = new Map<string, CrVarItem[]>();

  private readonly definers = new Map<string, Set<string>>();

  private readonly deferrals = new Map<string, CrIsDeferredVar>();

  constructor(
    private readonly items: CrVarItems,
    private readonly variantBases: ReadonlyMap<string, string>,
    private readonly isRuntimeVar: CrIsDeferredVar,
  ) {
    for (const item of [...items.universal, ...items.inherited.root, ...items.inherited.body]) {
      appendTo(this.globalByName, item.name, item);
    }

    for (const [key, keyItems] of items.byKey) {
      for (const item of keyItems) getOrInsert(this.definers, item.name, () => new Set()).add(key);
    }
  }

  isLocal(name: string): boolean {
    return this.items.local.has(name);
  }

  isDefinedOnElements(name: string): boolean {
    return this.definers.has(name);
  }

  deferredIn(scopeKeys: readonly string[]): CrIsDeferredVar {
    return getOrInsert(this.deferrals, scopeKeys.join(" "), () => {
      return (name) => this.isRuntimeVar(name) || this.isOpenIn(name, scopeKeys);
    });
  }

  mapFor(scopeKeys: readonly string[], region: CrRange): CrVarTable {
    return this.cachedLevel(`element|${scopeKeys.join(" ")}|${rangeKey(region)}`, () => {
      const own = scopeKeys.flatMap((key) => this.items.byKey.get(key) ?? []);
      const items = [...this.items.universal, ...own];

      return this.computeLevel(items, this.bodyMap(region), region, this.deferredIn(scopeKeys));
    });
  }

  definitionText(item: CrVarItem, scopeKeys: readonly string[], region: CrRange): string | null {
    const expanded = expandVars(trimWhitespaceTokens(item.tokens), this.mapFor(scopeKeys, region), new Set([item.name]), this.deferredIn(scopeKeys));

    return normalizedText(expanded);
  }

  private isOpenIn(name: string, scopeKeys: readonly string[]): boolean {
    const keys = this.definers.get(name);
    if (!keys) return false;

    for (const key of keys) if (!this.coveredBy(key, scopeKeys)) return true;

    return false;
  }

  private coveredBy(definer: string, scopeKeys: readonly string[]): boolean {
    const base = this.variantBases.get(definer);

    return scopeKeys.includes(definer) || (base !== undefined && scopeKeys.includes(base));
  }

  regionsFor(tokens: readonly unknown[], scopeKeys: readonly string[], base: CrRange): CrRange[] {
    const regions: CrRange[] = [base];
    for (const range of this.relevantRanges(tokens, scopeKeys)) {
      for (const region of [...regions]) {
        if (rangeWithin(region, range)) continue;

        const split = intersectRanges(region, range);
        if (split == null || regions.some((known) => rangeKey(known) === rangeKey(split))) continue;

        if (regions.length >= MAX_REGIONS) return regions;

        regions.push(split);
      }
    }

    return regions;
  }

  snapshot(): Record<string, string> {
    const map = this.mapFor([], UNBOUNDED);
    const out: Record<string, string> = emptyRecord();
    for (const [name, tokens] of map) {
      const text = stringifyVarTokens(tokens, map);
      if (text != null) out[name.slice(2)] = text;
    }

    return out;
  }

  private rootMap(region: CrRange): CrVarTable {
    return this.cachedLevel(`root|${rangeKey(region)}`, () => this.computeLevel([...this.items.universal, ...this.items.inherited.root], this.items.initial, region, this.isRuntimeVar));
  }

  private bodyMap(region: CrRange): CrVarTable {
    return this.cachedLevel(`body|${rangeKey(region)}`, () => this.computeLevel([...this.items.universal, ...this.items.inherited.body], this.rootMap(region), region, this.isRuntimeVar));
  }

  private cachedLevel(key: string, compute: () => CrVarTable): CrVarTable {
    return getOrInsert(this.maps, key, compute);
  }

  private computeLevel(items: readonly CrVarItem[], parent: CrVarTable, region: CrRange, isDeferred: CrIsDeferredVar): CrVarTable {
    const winners = levelWinners(items, region);
    if (winners.size === 0) return parent;

    const raw: CrVarTable = new Map(parent);
    for (const [name, item] of winners) raw.set(name, item.tokens);

    const computed: CrVarTable = new Map(parent);
    for (const [name, item] of winners) {
      const expanded = expandVars(item.tokens, raw, new Set([name]), isDeferred);
      if (expanded == null) computed.delete(name);
      else computed.set(name, expanded as TokenOrValue[]);
    }

    return computed;
  }

  private itemsNamed(name: string, scopeKeys: readonly string[]): CrVarItem[] {
    const own = scopeKeys.flatMap((key) => this.items.byKey.get(key) ?? []);

    return [...(this.globalByName.get(name) ?? []), ...own.filter((item) => item.name === name)];
  }

  private relevantRanges(tokens: readonly unknown[], scopeKeys: readonly string[]): CrRange[] {
    const pending = [...varNamesIn(tokens)];
    const seen = new Set(pending);
    const ranges = new Map<string, CrRange>();
    for (let name = pending.pop(); name !== undefined; name = pending.pop()) {
      for (const item of this.itemsNamed(name, scopeKeys)) {
        for (const range of item.condition) {
          if (!isUnbounded(range)) ranges.set(rangeKey(range), range);
        }

        for (const next of varNamesIn(item.tokens)) {
          if (!seen.has(next)) {
            seen.add(next);
            pending.push(next);
          }
        }
      }
    }

    return [...ranges.values()];
  }
}
