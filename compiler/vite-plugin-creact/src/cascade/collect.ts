import {cssWideKeywordDeclaration} from "../emit/css-wide-keywords.js";
import {appendTo, getOrInsert} from "../maps.js";
import {isUnbounded, rangeKey} from "./conditions.js";
import type {CrDiagnostics} from "./diagnostics.js";
import type {CrStyleItem} from "./key-cascade.js";
import {UNLAYERED} from "./layers.js";
import {ROOT_STYLE_KEYS, UNIVERSAL_STYLE_KEY} from "./root-keys.js";
import {ANY_TARGET} from "./selector.js";
import {declarationSite} from "./source-sites.js";
import type {CrCondition, CrDeclarationEntry, CrMatchedTarget, CrParsedSheet, CrPriority, CrSourceSite, CrStyleRecord, CrVarItems} from "./types.js";
import {customPropertyName, emptyVarItems} from "./var-items.js";
import type {CrSelectorContext} from "./selector-match.js";

export interface CrContextKey {
  readonly target: string;
  readonly when: CrSelectorContext;
}

export interface CrCollected {
  styleItems: Map<string, CrStyleItem[]>;
  varItems: CrVarItems;
  baseKeys: Set<string>;
  variantBases: Map<string, string>;
  mediaKeys: Map<string, Set<string>>;
  contexts: Map<string, CrContextKey>;
}

interface CrCollectEnv {
  readonly layerRanks: ReadonlyMap<string, number>;
  readonly isRuntimeVar: (name: string) => boolean;
  readonly diagnostics: CrDiagnostics;
}

type CrElementTarget = Extract<CrMatchedTarget, {kind: "class" | "context"}>;

function isElementTarget(target: CrMatchedTarget): target is CrElementTarget {
  return target.kind === "class" || target.kind === "context";
}

function isUnconditional(condition: CrCondition): boolean {
  const [only] = condition;

  return condition.length === 1 && only !== undefined && isUnbounded(only);
}

function styleKeyOf(target: CrMatchedTarget): string {
  if (isElementTarget(target)) return target.key;

  if (target.kind === "universal") return UNIVERSAL_STYLE_KEY;

  return ROOT_STYLE_KEYS[target.scope];
}

class Collector {
  readonly result: CrCollected = {
    styleItems: new Map(),
    varItems: emptyVarItems(),
    baseKeys: new Set(),
    variantBases: new Map(),
    mediaKeys: new Map(),
    contexts: new Map(),
  };

  private order = 0;

  private rules = 0;

  constructor(private readonly env: CrCollectEnv) {}

  addSheet(sheet: CrParsedSheet): void {
    for (const property of sheet.properties) {
      if (property.initial) this.result.varItems.initial.set(property.name, property.initial);

      if (!property.inherits) this.result.varItems.local.add(property.name);
    }

    for (const record of sheet.styles) this.addRecord(sheet.id, record);
  }

  private layerRank(layer: string): number {
    const ranks = this.env.layerRanks;

    return ranks.get(layer) ?? ranks.get(UNLAYERED) ?? 0;
  }

  private addRecord(fileId: string, record: CrStyleRecord): void {
    const layerRank = this.layerRank(record.layer);
    const rule = this.rules++;
    for (const entry of record.declarations) {
      this.warnRevertLayer(fileId, entry);
      const order = this.order++;
      for (const target of record.targets) {
        const priority = {
          important: entry.important,
          layerRank,
          specificity: target.specificity,
          rule,
          order,
        };
        this.addDeclaration(fileId, record, entry, target, priority);
      }
    }

    for (const target of record.targets) {
      if (target.kind === "universal") this.noteUniversal(record);

      if (target.kind === "context") {
        this.result.contexts.set(target.key, {target: target.target, when: target.when});
      }

      if (!isElementTarget(target)) continue;

      this.notePresence(target.key, record);
      if (target.kind === "class" && target.baseKey) {
        this.result.variantBases.set(target.key, target.baseKey);
      }
    }
  }

  private noteUniversal(record: CrStyleRecord): void {
    if (record.declarations.every((entry) => customPropertyName(entry.decl) !== null)) return;

    this.result.contexts.set(UNIVERSAL_STYLE_KEY, {target: ANY_TARGET, when: {}});
    this.notePresence(UNIVERSAL_STYLE_KEY, record);
  }

  private warnRevertLayer(fileId: string, entry: CrDeclarationEntry): void {
    const wide = cssWideKeywordDeclaration(entry.decl);
    if (wide?.keyword !== "revert-layer" || this.env.layerRanks.size <= 1) return;

    this.env.diagnostics.warn(declarationSite(entry.decl, fileId), `${wide.property}: revert-layer resets the property instead of rolling back to the previous cascade layer`);
  }

  private notePresence(key: string, record: CrStyleRecord): void {
    for (const range of record.condition) {
      if (isUnbounded(range)) {
        this.result.baseKeys.add(key);
        continue;
      }

      getOrInsert(this.result.mediaKeys, rangeKey(range), () => new Set<string>()).add(key);
    }
  }

  private addDeclaration(fileId: string, record: CrStyleRecord, entry: CrDeclarationEntry, target: CrMatchedTarget, priority: CrPriority): void {
    const name = customPropertyName(entry.decl);
    if (name === null) {
      appendTo(this.result.styleItems, styleKeyOf(target), {
        decl: entry.decl,
        starting: record.starting,
        priority,
        condition: record.condition,
        conv: record.conv,
        fileId,
        element: target.kind === "context" ? target.element : undefined,
      });

      return;
    }

    const tokens = entry.decl.property === "custom" ? entry.decl.value.value : [];
    const item = {name, tokens, priority, condition: record.condition};
    const site = declarationSite(entry.decl, fileId);
    if (this.env.isRuntimeVar(name) && !this.globalRuntimeVar(site, record, target, name)) return;

    const vars = this.result.varItems;
    if (isElementTarget(target)) appendTo(vars.byKey, target.key, item);
    else if (target.kind === "universal") {
      vars.universal.push(item);
      vars.local.add(name);
    } else vars.inherited[target.scope].push(item);
  }

  private globalRuntimeVar(site: CrSourceSite, record: CrStyleRecord, target: CrMatchedTarget, name: string): boolean {
    if (!isElementTarget(target) && isUnconditional(record.condition)) return true;

    this.env.diagnostics.warn(site, `runtime variable ${name} ignored: runtime variables are global, declare them unconditionally on :root`);

    return false;
  }
}

export function collectItems(sheets: readonly CrParsedSheet[], env: CrCollectEnv): CrCollected {
  const collector = new Collector(env);
  for (const sheet of sheets) collector.addSheet(sheet);

  return collector.result;
}
