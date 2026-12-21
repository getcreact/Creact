import type {Logger} from "vite";

import {emptyRecord} from "../maps.js";

import {compileSheets, type CrCompiledStyles, type CrCompileEnv} from "../cascade/compile.js";
import {CrDiagnostics, resolveDiagnosticsOptions} from "../cascade/diagnostics.js";
import {parseSheet} from "../cascade/stylesheet.js";
import type {CrParsedSheet, CrSheetEnv} from "../cascade/types.js";
import type {CrKeyframeTable, CrResolvedOptions, CrStyleTable} from "../types.js";

interface CrIngested {
  source: string;
  sheet: CrParsedSheet;
}

function copyTable(table: CrStyleTable): CrStyleTable {
  const out: CrStyleTable = emptyRecord();
  for (const [key, style] of Object.entries(table)) out[key] = {...style};

  return out;
}

function sameOrder(current: readonly string[] | null, next: readonly string[] | null): boolean {
  if (current === null || next === null) return current === next;

  return current.length === next.length && current.every((id, index) => id === next[index]);
}

export class StyleAccumulator {
  private readonly sources = new Map<string, CrIngested>();

  private readonly diagnostics: CrDiagnostics;

  private readonly sheetEnv: CrSheetEnv;

  private readonly compileEnv: CrCompileEnv;

  private order: readonly string[] | null = null;

  private compiled: CrCompiledStyles | null = null;

  private summaryFlushed = false;

  constructor(options: CrResolvedOptions) {
    const prefix = options.runtimeVarPrefix;
    const units = {
      rootFontSizePx: options.rootFontSizePx,
      emFontSizePx: options.rootFontSizePx,
      viewportWidth: options.viewportWidth,
      viewportHeight: options.viewportHeight,
    };
    this.diagnostics = new CrDiagnostics(resolveDiagnosticsOptions(options.diagnostics));
    this.sheetEnv = {conv: units, variantPseudos: new Set(options.variantPseudos)};
    this.compileEnv = {
      conv: units,
      isRuntimeVar: prefix.length > 0 ? (name) => name.startsWith(prefix) : () => false,
      diagnostics: this.diagnostics,
    };
  }

  setLogger(logger: Logger | null): void {
    this.diagnostics.logger = logger;
  }

  setRoot(root: string): void {
    this.diagnostics.root = root;
  }

  ingest(source: string, id: string): void {
    if (this.sources.get(id)?.source === source) return;

    this.sources.set(id, {source, sheet: parseSheet(source, id, this.sheetEnv)});
    this.invalidate();
  }

  remove(id: string): void {
    if (this.sources.delete(id)) this.invalidate();
  }

  setOrder(ids: readonly string[] | null): void {
    if (sameOrder(this.order, ids)) return;

    this.order = ids;
    this.invalidate();
  }

  snapshotAll(): CrCompiledStyles {
    return {
      styles: this.snapshot(),
      mq: this.snapshotMq(),
      vars: this.snapshotVars(),
      keyframes: this.snapshotKeyframes(),
    };
  }

  snapshot(): CrStyleTable {
    return copyTable(this.result().styles);
  }

  snapshotMq(): Record<string, CrStyleTable> {
    const out: Record<string, CrStyleTable> = emptyRecord();
    for (const [query, table] of Object.entries(this.result().mq)) out[query] = copyTable(table);

    return out;
  }

  snapshotVars(): Record<string, string> {
    return {...this.result().vars};
  }

  snapshotKeyframes(): CrKeyframeTable {
    const out: CrKeyframeTable = emptyRecord();
    const keyframes = this.result().keyframes;
    for (const name of Object.keys(keyframes).sort()) {
      const keyframe = keyframes[name];
      if (keyframe === undefined) continue;

      out[name] = {stops: keyframe.stops.map((stop) => ({offset: stop.offset, props: {...stop.props}}))};
    }

    return out;
  }

  flushSummary(): string | null {
    this.result();
    if (this.summaryFlushed) return null;

    this.summaryFlushed = true;
    const summary = this.diagnostics.summary();
    if (summary) this.diagnostics.log(summary);

    return summary;
  }

  errorSummary(): string | null {
    this.result();

    return this.diagnostics.errorSummary();
  }

  private invalidate(): void {
    this.compiled = null;
    this.summaryFlushed = false;
  }

  private orderedSheets(): CrParsedSheet[] {
    const ids = this.order ?? [...this.sources.keys()];

    return ids.flatMap((id) => {
      const ingested = this.sources.get(id);

      return ingested ? [ingested.sheet] : [];
    });
  }

  private result(): CrCompiledStyles {
    this.compiled ??= compileSheets(this.orderedSheets(), this.compileEnv);

    return this.compiled;
  }
}
