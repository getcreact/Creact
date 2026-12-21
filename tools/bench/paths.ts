import {existsSync} from "node:fs";
import path from "node:path";
import {option} from "../cli/args.js";
import {exeName, repoRoot} from "../system/process.js";
import BenchStopped from "./stopped.js";

function benchExe(args: readonly string[]): string {
  const explicit = option(args, "exe");
  if (explicit) return path.resolve(explicit);

  const buildDir = path.resolve(option(args, "build") ?? path.join(repoRoot, "build"));
  const name = exeName("creact_bench");
  const config = option(args, "config") ?? "Release";
  const candidates = [path.join(buildDir, "runtime", "bench", config, name), path.join(buildDir, "runtime", "bench", name)];
  const found = candidates.find((candidate) => existsSync(candidate));
  if (!found) {
    console.error(`[bench] no ${name} under ${buildDir}. Configure with -DCREACT_BUILD_BENCH=ON and build creact_bench.`);
    throw new BenchStopped("no bench executable", 1);
  }

  return found;
}

export interface BenchPaths {
  exe: string;
  out: string;
  scenesRoot: string;
  jsonFile: string;
}

export function benchPaths(args: readonly string[], defaultJsonName: string): BenchPaths {
  const exe = benchExe(args);
  const out = path.resolve(option(args, "out") ?? path.join(path.dirname(exe), "bench-out"));

  return {
    exe,
    out,
    scenesRoot: path.join(out, "scenes"),
    jsonFile: path.resolve(option(args, "json") ?? path.join(out, defaultJsonName)),
  };
}
