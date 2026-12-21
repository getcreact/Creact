import type {CrResolvedOptions} from "../types.js";

export type CrNativeModule = "browser-layout" | "svg-raster";

const FEATURE_MODULES: Readonly<Record<string, CrNativeModule>> = {svg: "svg-raster"};

const MODULE_MANIFEST_VERSION = 1;

export interface CrModuleManifest {
  readonly version: number;
  readonly modules: readonly CrNativeModule[];
}

export function optionModules(options: Pick<CrResolvedOptions, "browserLayout">): CrNativeModule[] {
  return options.browserLayout ? ["browser-layout"] : [];
}

export function featureModules(usesFeature: (feature: string) => boolean): CrNativeModule[] {
  return Object.entries(FEATURE_MODULES)
    .filter(([feature]) => usesFeature(feature))
    .map(([, module]) => module);
}

export function nativeModules(options: Pick<CrResolvedOptions, "browserLayout">, usesFeature: (feature: string) => boolean): CrNativeModule[] {
  return [...optionModules(options), ...featureModules(usesFeature)];
}

export function moduleManifestSource(modules: readonly CrNativeModule[]): string {
  const manifest: CrModuleManifest = {version: MODULE_MANIFEST_VERSION, modules};

  return `${JSON.stringify(manifest, null, 2)}\n`;
}

export function modulesDefine(modules: readonly CrNativeModule[]): Record<string, string> {
  return {__CREACT_MODULES__: JSON.stringify(modules)};
}
