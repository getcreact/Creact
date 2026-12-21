import {existsSync} from "node:fs";
import {join} from "node:path";
import {readPresets, resolveBinaryDir} from "../cmake/presets.js";
import {onPath, repoPath, repoRoot} from "../system/process.js";
import {findCMake} from "../toolchain/cmake.js";
import type {CMakePlan, SetupOptions} from "./types.js";

export function cmakePlan(options: SetupOptions, env: NodeJS.ProcessEnv): CMakePlan {
  const presets = readPresets();
  const usePreset = !options.explicitBuildDir && presets.configure.some((preset) => preset.name === options.presetName);
  const presetDir = usePreset ? resolveBinaryDir(presets.configure, options.presetName) : null;
  const buildDir = options.explicitBuildDir ? repoPath(options.explicitBuildDir) : (presetDir ?? join(repoRoot, "build"));

  return {cmake: findCMake(env) ?? "cmake", presets, usePreset, buildDir};
}

export function configureArgs(options: SetupOptions, plan: CMakePlan, shadercross: string | null, env: NodeJS.ProcessEnv): string[] {
  const args = plan.usePreset ? ["--preset", options.presetName] : ["-S", repoRoot, "-B", plan.buildDir, `-DCMAKE_BUILD_TYPE=${options.buildType}`, "-DCREACT_BUILD_TESTS=ON"];

  if (plan.usePreset && options.explicitBuildType) {
    args.push(`-DCMAKE_BUILD_TYPE=${options.explicitBuildType}`);
  }

  if (!plan.usePreset && !existsSync(join(plan.buildDir, "CMakeCache.txt")) && onPath("ninja", env)) {
    args.push("-G", "Ninja");
  }

  if (shadercross && !onPath("shadercross", env)) {
    args.push(`-DCREACT_SHADERCROSS_EXE=${shadercross}`);
  }

  args.push(...options.extraDefines);

  return args;
}

export function buildArgs(options: SetupOptions, plan: CMakePlan): string[] {
  const useBuildPreset = plan.usePreset && plan.presets.build.some((preset) => preset.name === options.presetName);
  if (!useBuildPreset) return ["--build", plan.buildDir, "--config", options.buildType, "-j"];

  return ["--build", "--preset", options.presetName, ...(options.explicitBuildType ? ["--config", options.explicitBuildType] : [])];
}
