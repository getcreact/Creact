import {existsSync, readFileSync} from "node:fs";
import {join} from "node:path";
import {repoPath, repoRoot} from "../system/process.js";

const CMAKE_BUILD_DIRS = ["build", "build-debug", "build-clang", "cmake-build-debug", "cmake-build-release", join("out", "build")];

export function buildDirCandidates(env: NodeJS.ProcessEnv): string[] {
  const dirs = CMAKE_BUILD_DIRS.map((dir) => join(repoRoot, dir));
  const fromEnv = env.CREACT_BUILD_DIR;
  if (fromEnv) dirs.unshift(repoPath(fromEnv));

  return dirs;
}

export function cmakeSettingPattern(name: string, prefix = ""): RegExp {
  return new RegExp(`^${prefix}${name}(?::[A-Z]+)?=(.*)$`, "m");
}

function readCache(dir: string): string | null {
  const cache = join(dir, "CMakeCache.txt");
  if (!existsSync(cache)) return null;

  try {
    return readFileSync(cache, "utf8");
  } catch {
    return null;
  }
}

function cacheValues(name: string, env: NodeJS.ProcessEnv): string[] {
  const pattern = cmakeSettingPattern(name);
  const values: string[] = [];
  for (const dir of buildDirCandidates(env)) {
    const hit = pattern.exec(readCache(dir) ?? "");
    if (hit) values.push(hit[1]?.trim() ?? "");
  }

  return values;
}

export function cacheValue(name: string, env: NodeJS.ProcessEnv): string | undefined {
  return cacheValues(name, env)[0];
}

export function existingCachePath(name: string, env: NodeJS.ProcessEnv): string | null {
  return cacheValues(name, env).find((value) => value && existsSync(value)) ?? null;
}
