import {validateFeaturesOptions} from "./bundle/on-demand-features.js";
import {validateGlobalsOptions} from "./bundle/on-demand-globals.js";
import {resolveDiagnosticsOptions} from "./cascade/diagnostics.js";
import {JSX_IMPORT_SOURCE} from "./runtime/entry.js";
import type {CrPluginOptions, CrResolvedOptions} from "./types.js";
import {isVariantPseudo, VARIANT_PSEUDOS} from "./variant-pseudo.js";

const TARGETS: readonly CrResolvedOptions["target"][] = ["es2020", "es2022"];

export const DEFAULT_OPTIONS: Readonly<CrResolvedOptions> = {
  target: "es2020",
  assetsBase: "/ui",
  jsxIntrinsicShim: true,
  shimInDev: true,
  styleOutputName: "creact-styles.json",
  varsOutputName: "creact-vars.json",
  mqOutputName: "creact-styles-mq.json",
  keyframesOutputName: "creact-keyframes.json",
  fontsOutputName: "creact-fonts.json",
  variantPseudos: [...VARIANT_PSEUDOS],
  runtimeJsEntry: JSX_IMPORT_SOURCE,
  runtimeVarPrefix: "--cr-runtime-",
  rootFontSizePx: 16,
  viewportWidth: 1280,
  viewportHeight: 720,
  diagnostics: resolveDiagnosticsOptions(undefined),
  globals: {},
  features: {},
  browserLayout: true,
};

function fail(message: string): never {
  throw new Error(`[creact] ${message}`);
}

function validateVariantPseudos(pseudos: readonly string[]): void {
  for (const pseudo of pseudos) {
    if (!isVariantPseudo(pseudo)) {
      fail(`variantPseudos contains "${pseudo}". Allowed: ${VARIANT_PSEUDOS.join(", ")}`);
    }
  }
}

function validateTarget(target: string): void {
  if (!TARGETS.includes(target as CrResolvedOptions["target"])) {
    fail(`target must be one of ${TARGETS.join(", ")}, got "${target}"`);
  }
}

function validateBrowserLayout(browserLayout: unknown): void {
  if (typeof browserLayout !== "boolean") {
    fail(`browserLayout must be true or false, got ${JSON.stringify(browserLayout)}`);
  }
}

function validatePositive(name: string, value: number): void {
  if (!Number.isFinite(value) || value <= 0) {
    fail(`${name} must be a finite number greater than 0, got ${value}`);
  }
}

function validateRuntimeVarPrefix(prefix: string): void {
  if (prefix !== "" && !prefix.startsWith("--")) {
    fail(`runtimeVarPrefix must be "" or start with "--", got "${prefix}"`);
  }
}

const DIAGNOSTIC_LEVELS: readonly string[] = ["warn", "error", "off"];

const DIAGNOSTIC_KEYS: readonly string[] = ["level", "ignore", "overlay"];

function isIgnorePatternList(value: unknown): boolean {
  return Array.isArray(value) && value.every((pattern) => typeof pattern === "string" || pattern instanceof RegExp);
}

function validateDiagnosticsLevel(name: string, level: unknown): void {
  if (typeof level !== "string" || !DIAGNOSTIC_LEVELS.includes(level)) {
    fail(`${name} must be one of ${DIAGNOSTIC_LEVELS.join(", ")}, got ${JSON.stringify(level)}`);
  }
}

function validateDiagnostics(value: unknown): void {
  if (value == null) return;

  if (typeof value === "string") {
    validateDiagnosticsLevel("diagnostics", value);

    return;
  }

  if (typeof value !== "object") fail("diagnostics must be a level string or an object");

  const unknownKey = Object.keys(value).find((key) => !DIAGNOSTIC_KEYS.includes(key));
  if (unknownKey) fail(`unknown diagnostics option "${unknownKey}". Allowed: ${DIAGNOSTIC_KEYS.join(", ")}`);

  const {level, ignore, overlay} = value as Partial<Record<string, unknown>>;
  if (level != null) validateDiagnosticsLevel("diagnostics.level", level);

  if (ignore != null && !isIgnorePatternList(ignore)) {
    fail("diagnostics.ignore must be an array of strings or regular expressions");
  }

  if (overlay != null && typeof overlay !== "boolean") fail("diagnostics.overlay must be a boolean");
}

function validate(resolved: CrResolvedOptions): CrResolvedOptions {
  validateVariantPseudos(resolved.variantPseudos);
  validateTarget(resolved.target);
  validateBrowserLayout(resolved.browserLayout);
  validatePositive("rootFontSizePx", resolved.rootFontSizePx);
  validatePositive("viewportWidth", resolved.viewportWidth);
  validatePositive("viewportHeight", resolved.viewportHeight);
  validateRuntimeVarPrefix(resolved.runtimeVarPrefix);
  validateGlobalsOptions(resolved.globals);
  validateFeaturesOptions(resolved.features);

  return resolved;
}

function validateOptionName(name: string): void {
  if (!Object.hasOwn(DEFAULT_OPTIONS, name)) {
    fail(`unknown option "${name}". Allowed: ${Object.keys(DEFAULT_OPTIONS).join(", ")}`);
  }
}

function providedOptions(options: CrPluginOptions): Partial<CrResolvedOptions> {
  const provided: Record<string, unknown> = {};
  for (const [name, value] of Object.entries(options)) {
    validateOptionName(name);
    if (value != null) provided[name] = value;
  }

  return provided;
}

export function resolveOptions(options: CrPluginOptions | undefined): CrResolvedOptions {
  validateDiagnostics(options?.diagnostics);

  return validate({
    ...DEFAULT_OPTIONS,
    variantPseudos: [...DEFAULT_OPTIONS.variantPseudos],
    ...providedOptions(options ?? {}),
    diagnostics: resolveDiagnosticsOptions(options?.diagnostics),
  });
}
