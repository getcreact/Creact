import type {Declaration} from "lightningcss";

import {appendTo} from "../maps.js";
import type {CrUnitConverter, CrVarTable} from "../types.js";
import {rangeKey} from "./conditions.js";
import type {CrCondition, CrRange} from "./types.js";
import type {CrDeclarationEmitter, CrEffectValue} from "./declaration-effect.js";
import {pseudoElementEffect} from "./pseudo-element.js";
import {declarationTokens, varNamesIn} from "./var-items.js";
import {foldWhiteSpaceParts, hasWhiteSpacePart} from "./white-space-parts.js";
import {declarationSite} from "./source-sites.js";
import type {CrVarResolver} from "./var-resolver.js";
import type {CrPriority, CrPseudoElement, CrSourceSite} from "./types.js";

export interface CrStyleItem {
  readonly decl: Declaration;
  readonly starting: boolean;
  readonly priority: CrPriority;
  readonly condition: CrCondition;
  readonly conv: CrUnitConverter;
  readonly fileId: string;
  readonly element?: CrPseudoElement;
}

export interface CrPropEntry {
  readonly item: CrStyleItem;
  readonly range: CrRange;
  readonly region: number;
  readonly value: CrEffectValue;
}

export type CrRangeWinners = Map<string, CrPropEntry>;

const NO_VARS: CrVarTable = new Map();

function earlierValue(entries: readonly CrPropEntry[] | undefined, range: CrRange): CrEffectValue | undefined {
  const key = rangeKey(range);
  let value: CrEffectValue | undefined;
  for (const entry of entries ?? []) if (rangeKey(entry.range) === key) value = entry.value;

  return value;
}

function rangeWinners(entries: readonly CrPropEntry[]): CrRangeWinners {
  const winners: CrRangeWinners = new Map();
  for (const entry of entries) winners.set(rangeKey(entry.range), entry);

  return winners;
}

export class CrKeyCascade {
  constructor(
    private readonly emitter: CrDeclarationEmitter,
    private readonly resolver: CrVarResolver,
    private readonly warn: (where: CrSourceSite, message: string) => void,
  ) {}

  winners(items: readonly CrStyleItem[], scopeKeys: readonly string[]): Map<string, CrRangeWinners> {
    const byProp = new Map<string, CrPropEntry[]>();
    for (const item of items) {
      for (const range of item.condition) this.addItemEntries(item, range, scopeKeys, byProp);
    }

    const out = new Map<string, CrRangeWinners>();
    for (const [prop, entries] of byProp) out.set(prop, rangeWinners(entries));

    return out;
  }

  private addItemEntries(item: CrStyleItem, range: CrRange, scopeKeys: readonly string[], byProp: Map<string, CrPropEntry[]>): void {
    const tokens = declarationTokens(item.decl);
    const usesVars = varNamesIn(tokens).size > 0;
    const regions = usesVars ? this.resolver.regionsFor(tokens, scopeKeys, range) : [range];
    let first: ReadonlyMap<string, CrEffectValue> | null = null;
    for (const [region, bounds] of regions.entries()) {
      const emitted = this.emitter.effect({
        decl: item.decl,
        starting: item.starting,
        fileId: item.fileId,
        conv: item.conv,
        vars: usesVars ? this.resolver.mapFor(scopeKeys, bounds) : NO_VARS,
        isDeferred: this.resolver.deferredIn(scopeKeys),
      });
      const whole = hasWhiteSpacePart(emitted) ? foldWhiteSpaceParts(emitted, earlierValue(byProp.get("whiteSpace"), bounds)) : emitted;
      const effect = item.element ? pseudoElementEffect(item.element, whole, (message) => this.warn(declarationSite(item.decl, item.fileId), message)) : whole;
      for (const [prop, value] of effect) {
        if (first?.has(prop) && first.get(prop) === value) continue;

        appendTo(byProp, prop, {item, range: bounds, region, value});
      }

      first ??= effect;
    }
  }
}
