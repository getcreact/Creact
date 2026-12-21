import {StyleAccumulator} from "../../src/extract/accumulator";
import type {CrCompiledStyles} from "../../src/cascade/compile";
import type {CrResolvedOptions, CrStyleTable} from "../../src/types";
import {captureLogger, SILENT_LOGGER} from "./logger";
import {TEST_OPTIONS} from "./options";

export interface CrExtracted extends CrCompiledStyles {
  warnings: string[];
}

export function createAccumulator(options: Partial<CrResolvedOptions> = {}): StyleAccumulator {
  const acc = new StyleAccumulator({...TEST_OPTIONS, ...options});
  acc.setLogger(SILENT_LOGGER);

  return acc;
}

export function extractFiles(files: Record<string, string>, options: Partial<CrResolvedOptions> = {}): CrExtracted {
  const warnings: string[] = [];
  const acc = createAccumulator(options);
  acc.setLogger(captureLogger((_level, message) => warnings.push(message)));
  for (const [id, css] of Object.entries(files)) acc.ingest(css, id);

  return {...acc.snapshotAll(), warnings};
}

export function extract(css: string, options: Partial<CrResolvedOptions> = {}): CrExtracted {
  return extractFiles({"test.css": css}, options);
}

export function droppedWarnings(result: CrExtracted): string[] {
  return result.warnings.filter((w) => w.includes("dropped: "));
}

export function summaryOf(css: string): string | null {
  const acc = createAccumulator();
  acc.ingest(css, "test.css");

  return acc.flushSummary();
}

export function stylesOf(css: string, options: Partial<CrResolvedOptions> = {}): CrStyleTable {
  return extract(css, options).styles;
}

export function varsOf(css: string): Record<string, string> {
  return extract(css).vars;
}

export function styleOf(css: string, key = "x"): Record<string, unknown> {
  return extract(css).styles[key] ?? {};
}

export function declarationsStyle(declarations: string): Record<string, unknown> {
  return styleOf(`.x{${declarations}}`);
}

export function declarationsSummary(declarations: string): string | null {
  return summaryOf(`.x{${declarations}}`);
}
