import {flag, option} from "../cli/args.js";
import type {SetupOptions} from "./types.js";

export default function setupOptions(args: readonly string[], env: NodeJS.ProcessEnv): SetupOptions {
  const explicitBuildType = option(args, "build-type");

  return {
    presetName: option(args, "preset") ?? env.CREACT_CMAKE_PRESET ?? "desktop",
    explicitBuildDir: option(args, "build-dir") ?? env.CREACT_BUILD_DIR,
    explicitBuildType,
    buildType: explicitBuildType ?? "Release",
    skipBuild: flag(args, "skip-build"),
    dryRun: flag(args, "dry-run"),
    allowMissingShadercross: flag(args, "allow-missing-shadercross") || env.CREACT_ALLOW_MISSING_SHADERCROSS === "1",
    extraDefines: args.filter((arg) => arg.startsWith("-D")),
  };
}
