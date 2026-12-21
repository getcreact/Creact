import {existsSync} from "node:fs";
import {join} from "node:path";
import {cacheValue, cmakeSettingPattern} from "../cmake/cache.js";
import {isWindows, onPath} from "../system/process.js";
import {atLeast, toolVersion} from "../system/version.js";
import {type Check, fail, pass, warn} from "./check.js";
import probeVisualStudio from "./visual-studio.js";

const CMAKE_TRUTHY = /^(1|on|true|yes|y)$/i;

const CMAKE_FALSY = /^(0|off|false|no|n|ignore|notfound)$/i;

function settingValue(name: string, defines: readonly string[], env: NodeJS.ProcessEnv): string | undefined {
  const pattern = cmakeSettingPattern(name, "-D");
  for (const d of defines) {
    const hit = pattern.exec(d);
    if (hit) return hit[1];
  }

  return env[name] ?? cacheValue(name, env);
}

function settingMatches(name: string, defines: readonly string[], pattern: RegExp, env: NodeJS.ProcessEnv): boolean {
  const value = settingValue(name, defines, env);

  return value !== undefined && pattern.test(value.trim());
}

function needsAppleSdl3CMake(defines: readonly string[], env: NodeJS.ProcessEnv): boolean {
  if (process.platform !== "darwin") return false;

  if (settingMatches("CREACT_USE_SYSTEM_SDL3", defines, CMAKE_TRUTHY, env)) return false;

  return !settingMatches("CREACT_BACKEND_SDL3GPU", defines, CMAKE_FALSY, env);
}

function cmakeInstallHint(): string {
  if (isWindows) return "winget install Kitware.CMake  (or https://cmake.org/download)";

  if (process.platform === "darwin") return "brew install cmake";

  return "sudo apt-get install cmake  (or https://cmake.org/download)";
}

function visualStudioCMake(env: NodeJS.ProcessEnv): string | null {
  const vs = isWindows ? probeVisualStudio(env) : null;
  if (!vs) return null;

  const ideExtensions = join(vs.path, "Common7", "IDE", "CommonExtensions", "Microsoft");
  const bundled = join(ideExtensions, "CMake", "CMake", "bin", "cmake.exe");

  return existsSync(bundled) ? bundled : null;
}

export function findCMake(env: NodeJS.ProcessEnv): string | null {
  return onPath("cmake", env) ?? visualStudioCMake(env);
}

function appleFloorFailure(label: string, versionText: string, install: string): Check {
  return fail(label, `${versionText}: vendored SDL3 on macOS needs 3.24`, [
    install,
    "Or avoid the vendored SDL3, either of which builds on 3.21:",
    "  bun run setup -- -DCREACT_USE_SYSTEM_SDL3=ON",
    "  bun run setup -- -DCREACT_BACKEND_SDL3GPU=false -DCREACT_BACKEND_OPENGL=true",
  ]);
}

function offPathWarning(label: string, versionText: string, exe: string): Check {
  return warn(label, `${versionText}, bundled with Visual Studio but not on PATH`, [
    `Found by vswhere: ${exe}`,
    "`bun run setup` uses it from there. To run cmake yourself, add its folder to",
    'PATH or start an "x64 Native Tools Command Prompt for VS".',
  ]);
}

export function checkCMake(defines: readonly string[], env: NodeJS.ProcessEnv): Check {
  const appleFloor = needsAppleSdl3CMake(defines, env);
  const label = appleFloor ? "cmake >= 3.24" : "cmake >= 3.21";
  const install = cmakeInstallHint();

  const exe = findCMake(env);
  if (!exe) return fail(label, "not found on PATH", [install]);

  const version = toolVersion(exe);
  if (!version) return fail(label, "could not parse `cmake --version`", [install]);

  if (!atLeast(version, 3, 21)) return fail(label, `${version.raw} is too old`, [install]);

  if (appleFloor && !atLeast(version, 3, 24)) return appleFloorFailure(label, version.raw, install);

  if (!onPath("cmake", env)) return offPathWarning(label, version.raw, exe);

  return pass(label, version.raw);
}
