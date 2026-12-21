export type CrModuleName = "browser-layout" | "svg-raster";

export type CrLayoutMode = "browser" | "native";

const DEFAULT_MODULES: readonly CrModuleName[] = ["browser-layout"];

declare const __CREACT_MODULES__: readonly string[] | undefined;

export function configuredModules(): readonly string[] {
  try {
    return Array.isArray(__CREACT_MODULES__) ? __CREACT_MODULES__ : DEFAULT_MODULES;
  } catch {
    return DEFAULT_MODULES;
  }
}

export function layoutModeOf(modules: readonly string[]): CrLayoutMode {
  return modules.includes("browser-layout") ? "browser" : "native";
}
