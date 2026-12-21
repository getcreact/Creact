import type {BuildOptions} from "esbuild";

import type {CrFeature} from "./on-demand-features.js";
import type {CrOnDemandGlobal} from "./on-demand-globals.js";

export interface CrGlobalsOptions {
  include?: readonly CrOnDemandGlobal[];
  exclude?: readonly CrOnDemandGlobal[];
}

export interface CrFeaturesOptions {
  include?: readonly CrFeature[];
  exclude?: readonly CrFeature[];
}

export interface CrOnDemandModules {
  isRuntime(id: string): boolean;
  gateOf(id: string): string | null;
}

export interface CrOnDemandSelection {
  scan(code: string, file: string): boolean;
  require(gates: readonly string[]): void;
  keeps(gate: string): boolean;
}

export interface CrFeatureUsage {
  uses(feature: string): boolean;
}

export type CrCompiledTable = Readonly<Record<string, Readonly<Record<string, unknown>>>>;

export interface CrCompiledStylesView {
  readonly styles: CrCompiledTable;
  readonly mq: Readonly<Record<string, CrCompiledTable>>;
  readonly vars: Readonly<Record<string, string>>;
  readonly keyframes: Readonly<Record<string, unknown>>;
}

export interface CrBuildAppBundleOptions {
  entry: string;
  outDir: string;
  target?: "es2020" | "es2022";
  mode?: "production" | "development";
  runtimeJsEntry?: string;
  assetsBase?: string;
  cwd?: string;
  globals?: CrGlobalsOptions;
  features?: CrFeaturesOptions;
  browserLayout?: boolean;
  esbuild?: Partial<BuildOptions>;
}

export interface CrBuildAppBundleResult {
  bundlePath: string;
  sourcemapPath: string | null;
  modulesManifestPath: string;
}
