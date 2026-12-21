import {getOrInsert} from "../maps.js";
import type {CrDropCategory, CrKeyframeTable, CrStyleTable, CrUnitConverter} from "../types.js";
import type {CrCandidate} from "./candidate.js";
import {collectItems, type CrCollected} from "./collect.js";
import {CrDeclarationEmitter} from "./declaration-effect.js";
import type {CrDiagnostics} from "./diagnostics.js";
import {CrKeyCascade, type CrPropEntry, type CrRangeWinners} from "./key-cascade.js";
import {compileKeyframes, keyframeVarNames, keyframesInCascadeOrder, keyframesSite} from "./keyframes.js";
import {rankLayers} from "./layers.js";
import {byPriority} from "./priority.js";
import {isSystemVar} from "./system-values.js";
import {writeTables} from "./table-writer.js";
import type {CrKeyframesRecord, CrParsedSheet} from "./types.js";
import {cssWideKeyword, hasUaDefault, isUaRollback} from "./ua-defaults.js";
import {definitionCandidates, withoutUnusedDefinitions} from "./var-definitions.js";
import {CrVarResolver} from "./var-resolver.js";

export interface CrCompiledStyles {
  readonly styles: CrStyleTable;
  readonly mq: Record<string, CrStyleTable>;
  readonly vars: Record<string, string>;
  readonly keyframes: CrKeyframeTable;
}

export interface CrCompileEnv {
  readonly conv: CrUnitConverter;
  readonly isRuntimeVar: (name: string) => boolean;
  readonly diagnostics: CrDiagnostics;
}

type CrKeyWinners = Map<string, CrRangeWinners>;

const BASE_SCOPE = 0;

const VARIANT_SCOPE = 1;

function inheritedUnchanged(entry: CrPropEntry, base: CrPropEntry | undefined): boolean {
  return base !== undefined && base.item === entry.item && base.value === entry.value;
}

class Compiler {
  private readonly collected: CrCollected;

  private readonly resolver: CrVarResolver;

  private readonly cascade: CrKeyCascade;

  private readonly winners = new Map<string, CrKeyWinners>();

  private readonly candidates: CrCandidate[] = [];

  private readonly layerRanks: ReadonlyMap<string, number>;

  constructor(
    private readonly sheets: readonly CrParsedSheet[],
    private readonly env: CrCompileEnv,
  ) {
    for (const sheet of sheets) {
      for (const note of sheet.notes) env.diagnostics.note(sheet.id, note);
    }

    this.layerRanks = rankLayers(sheets.flatMap((sheet) => sheet.layers));
    this.collected = collectItems(sheets, {...env, layerRanks: this.layerRanks});
    this.resolver = new CrVarResolver(this.collected.varItems, this.collected.variantBases, env.isRuntimeVar);
    this.cascade = new CrKeyCascade(new CrDeclarationEmitter(env.diagnostics, env.isRuntimeVar), this.resolver, (site, message) => env.diagnostics.warn(site, message));
  }

  compile(): CrCompiledStyles {
    const keys = new Set([...this.collected.styleItems.keys(), ...this.collected.varItems.byKey.keys()]);
    for (const key of keys) {
      this.emitKey(key);
      this.emitDefinitions(key);
    }

    const candidates = withoutUnusedDefinitions(this.candidates);
    const {styles, mq} = writeTables(candidates, {
      ...this.collected,
      isLocalVar: (name) => this.resolver.isLocal(name),
    });

    return {
      styles,
      mq,
      vars: this.resolver.snapshot(),
      keyframes: this.keyframes(),
    };
  }

  private keyWinners(scopeKeys: readonly string[]): CrKeyWinners {
    return getOrInsert(this.winners, scopeKeys.join(" "), () => {
      const items = byPriority(scopeKeys.flatMap((scopeKey) => this.collected.styleItems.get(scopeKey) ?? []));

      return this.cascade.winners(items, scopeKeys);
    });
  }

  private emitKey(key: string): void {
    const base = this.collected.variantBases.get(key);
    if (base) {
      this.emitVariant(key, base);

      return;
    }

    const family = this.collected.contexts.get(key)?.target ?? key;
    for (const [prop, ranges] of this.keyWinners([key])) {
      for (const entry of ranges.values()) this.add(key, family, prop, entry, BASE_SCOPE);
    }
  }

  private emitVariant(key: string, base: string): void {
    const baseWinners = this.keyWinners([base]);
    const variantItems = new Set(this.collected.styleItems.get(key) ?? []);
    for (const [prop, ranges] of this.keyWinners([base, key])) {
      for (const [query, entry] of ranges) {
        const inherited = baseWinners.get(prop)?.get(query);
        if (!variantItems.has(entry.item) && inheritedUnchanged(entry, inherited)) continue;

        this.add(key, base, prop, entry, VARIANT_SCOPE);
      }
    }
  }

  private emitDefinitions(key: string): void {
    const items = this.collected.varItems.byKey.get(key);
    if (!items) return;

    const base = this.collected.variantBases.get(key);
    const family = this.collected.contexts.get(key)?.target ?? base ?? key;
    const scopeKeys = base ? [base, key] : [key];
    const scope = base ? VARIANT_SCOPE : BASE_SCOPE;
    this.candidates.push(...definitionCandidates(items, {key, family, scopeKeys, scope}, this.resolver));
  }

  private add(key: string, family: string, prop: string, entry: CrPropEntry, scope: number): void {
    this.candidates.push({
      key,
      family,
      range: entry.range,
      prop,
      value: entry.value,
      rank: {priority: entry.item.priority, scope, region: entry.region},
      resetsUaDefault: this.resetsUaDefault(key, prop, entry),
    });
  }

  private resetsUaDefault(key: string, prop: string, entry: CrPropEntry): boolean {
    if (entry.value !== null || !hasUaDefault(prop)) return false;

    const keyword = cssWideKeyword(entry.item.decl);
    if (isUaRollback(keyword)) return false;

    return keyword !== undefined || this.collected.contexts.has(key);
  }

  private keyframes(): CrKeyframeTable {
    const vars = this.resolver.mapFor([], {});
    const ordered = keyframesInCascadeOrder(this.sheets, this.layerRanks);
    for (const keyframes of ordered) this.warnElementVarsIn(keyframes.sheetId, keyframes.record);

    const {diagnostics, isRuntimeVar} = this.env;
    const inputs = ordered.map((keyframes) => {
      const site = keyframesSite(keyframes);

      return {
        name: keyframes.record.name,
        rule: keyframes.record.rule,
        context: {
          vars,
          warn: (message: string) => diagnostics.warn(site, message),
          drop: (category: CrDropCategory, detail: string) => diagnostics.drop(site, category, detail),
          isRuntimeVar,
        },
      };
    });

    return compileKeyframes(inputs, this.env.conv);
  }

  private warnElementVarsIn(sheetId: string, record: CrKeyframesRecord): void {
    for (const name of keyframeVarNames(record.rule)) {
      if (!this.resolver.isDefinedOnElements(name)) continue;

      this.env.diagnostics.warn(sheetId, `@keyframes ${record.name} reads ${name} from :root only (element values of ${name} are ignored)`);
    }
  }
}

export function compileSheets(sheets: readonly CrParsedSheet[], env: CrCompileEnv): CrCompiledStyles {
  env.diagnostics.startBuild();
  const isRuntimeVar = (name: string) => isSystemVar(name) || env.isRuntimeVar(name);

  return new Compiler(sheets, {...env, isRuntimeVar}).compile();
}
