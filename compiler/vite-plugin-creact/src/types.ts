import type {TokenOrValue} from "lightningcss";
import type {CrFeaturesOptions, CrGlobalsOptions} from "./bundle/types.js";
import type {CrSelectorContext} from "./cascade/selector-match.js";

export type CrVariantPseudo = "hover" | "active" | "focus";

export interface CrPluginOptions {
  target?: "es2020" | "es2022";

  assetsBase?: string;

  jsxIntrinsicShim?: boolean;

  shimInDev?: boolean;

  styleOutputName?: string;

  varsOutputName?: string;

  mqOutputName?: string;

  keyframesOutputName?: string;

  fontsOutputName?: string;

  variantPseudos?: CrVariantPseudo[];

  runtimeJsEntry?: string;

  features?: CrFeaturesOptions;

  runtimeVarPrefix?: string;

  rootFontSizePx?: number;

  viewportWidth?: number;

  viewportHeight?: number;

  diagnostics?: CrDiagnosticsLevel | Partial<CrDiagnosticsOptions>;

  globals?: CrGlobalsOptions;

  browserLayout?: boolean;
}

type CrDiagnosticsLevel = "warn" | "error" | "off";

export type CrIgnorePattern = string | RegExp;

export interface CrDiagnosticsOptions {
  level: CrDiagnosticsLevel;
  ignore: CrIgnorePattern[];
  overlay: boolean;
}

export interface CrResolvedOptions {
  target: "es2020" | "es2022";
  assetsBase: string;
  jsxIntrinsicShim: boolean;
  shimInDev: boolean;
  styleOutputName: string;
  varsOutputName: string;
  mqOutputName: string;
  keyframesOutputName: string;
  fontsOutputName: string;
  variantPseudos: CrVariantPseudo[];
  runtimeJsEntry: string;
  features: CrFeaturesOptions;
  runtimeVarPrefix: string;
  rootFontSizePx: number;
  viewportWidth: number;
  viewportHeight: number;
  diagnostics: CrDiagnosticsOptions;
  globals: CrGlobalsOptions;
  browserLayout: boolean;
}

export type CrStyleValue = number | string | boolean;
export type CrNormalizedStyle = Record<string, CrStyleValue>;

export type CrStyleEntryValue = CrStyleValue | null | Record<string, number> | string[] | CrSelectorContext;
export type CrStyleEntry = Record<string, CrStyleEntryValue>;
export type CrStyleTable = Record<string, CrStyleEntry>;

export interface CrRgbaColor {
  r: number;
  g: number;
  b: number;
  a: number;
}

export interface CrCoercedLength {
  ok: boolean;
  value?: CrStyleValue;
  reason?: string;
}

export interface CrUnitConverter {
  rootFontSizePx: number;
  emFontSizePx: number;
  viewportWidth: number;
  viewportHeight: number;
}

export type CrVarTable = Map<string, TokenOrValue[]>;

export interface CrEmitContext {
  out: CrNormalizedStyle;
  vars: CrVarTable;
  warn: (message: string) => void;
  drop: (category: CrDropCategory, detail: string) => void;
  conv: CrUnitConverter;
  isRuntimeVar: (name: string) => boolean;
}

export type CrDropCategory =
  | "gradient"
  | "shadow"
  | "animation"
  | "transform"
  | "filter"
  | "transition"
  | "unsupported-prop"
  | "unsupported-value"
  | "unresolved-var"
  | "unsupported-unit"
  | "unsupported-color"
  | "unsupported-rule";

export interface CrKeyframeStopOut {
  offset: number;
  props: Record<string, CrStyleValue>;
}

interface CrKeyframeOut {
  stops: CrKeyframeStopOut[];
}

export type CrKeyframeTable = Record<string, CrKeyframeOut>;
