import type {CMakePresets} from "../cmake/presets.js";

export interface SetupOptions {
  readonly presetName: string;
  readonly explicitBuildDir: string | undefined;
  readonly explicitBuildType: string | undefined;
  readonly buildType: string;
  readonly skipBuild: boolean;
  readonly dryRun: boolean;
  readonly allowMissingShadercross: boolean;
  readonly extraDefines: readonly string[];
}

export interface CMakePlan {
  readonly cmake: string;
  readonly presets: CMakePresets;
  readonly usePreset: boolean;
  readonly buildDir: string;
}
