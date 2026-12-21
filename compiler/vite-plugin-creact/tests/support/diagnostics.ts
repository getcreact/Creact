import {CrDiagnostics} from "../../src/cascade/diagnostics";
import type {CrSourceSite} from "../../src/cascade/types";
import {resolveOptions} from "../../src/options";
import type {CrDiagnosticsOptions, CrPluginOptions} from "../../src/types";
import {createAccumulator} from "./extract";
import {captureLogger} from "./logger";

export interface CrLoggedLine {
  readonly level: string;
  readonly message: string;
}

export const FLOAT: CrSourceSite = {
  file: "src/a.css",
  line: 1,
  column: 6,
  selector: ".a",
  declaration: "float: left",
  property: "float",
};

export const CLEAR: CrSourceSite = {...FLOAT, declaration: "clear: both", property: "clear"};

export const WILL_CHANGE: CrSourceSite = {...FLOAT, line: 2, declaration: "will-change: transform", property: "will-change"};

export function collectDiagnostics(options: Partial<CrDiagnosticsOptions> = {}) {
  const lines: CrLoggedLine[] = [];
  const diagnostics = new CrDiagnostics({level: "warn", ignore: [], overlay: true, ...options});
  diagnostics.logger = captureLogger((level, message) => lines.push({level, message}));

  return {diagnostics, lines, messages: () => lines.map((line) => line.message)};
}

export function diagnosedSheet(css: string, diagnostics?: CrPluginOptions["diagnostics"]) {
  const lines: CrLoggedLine[] = [];
  const accumulator = createAccumulator({diagnostics: resolveOptions({diagnostics}).diagnostics});
  accumulator.setLogger(captureLogger((level, message) => lines.push({level, message})));
  accumulator.ingest(css, "src/a.css");
  accumulator.snapshot();
  const summary = accumulator.flushSummary();

  return {
    warnings: lines.filter((line) => line.level === "warn").map((line) => line.message),
    errors: lines.filter((line) => line.level === "error").map((line) => line.message),
    summary,
    failure: accumulator.errorSummary(),
  };
}

export function locatedWarnings(css: string, diagnostics?: CrPluginOptions["diagnostics"]): string[] {
  return diagnosedSheet(css, diagnostics).warnings.filter((warning) => warning.startsWith("[creact] src/a.css:"));
}
