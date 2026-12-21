import {existsSync, readFileSync, writeFileSync} from "node:fs";
import path from "node:path";

import {flag, positionals} from "../cli/args.js";
import {run} from "../system/process.js";
import {benchPaths} from "./paths.js";
import BenchStopped from "./stopped.js";
import {formatMemoryReport, type MemoryRow, memoryReport, memoryRow} from "./memory.js";
import compareReports from "./report.js";
import type {BenchReport} from "./types.js";
import {buildScene, copyShaders, gzipBytes, sceneEntries, sceneName} from "./scenes.js";

const PASSTHROUGH = ["--frames", "--warmup", "--scene", "--driver"];
const MEMORY_PASSTHROUGH = ["--frames", "--warmup", "--driver"];

function usage(): never {
  console.error(
    [
      "usage:",
      "  bun run bench --build <cmake build dir> [--config Release] [--exe path] [--out dir] [--json file]",
      "                [--frames N] [--warmup N] [--scene NAME]... [--driver NAME]",
      "  bun run bench --memory --build <cmake build dir> [same options]: one process per scene,",
      "                memory added by creact over a GPU device only baseline",
      "  bun run bench --compare <base.json> <top.json>",
    ].join("\n"),
  );
  throw new BenchStopped("usage", 2);
}

function readReport(file: string): BenchReport {
  return JSON.parse(readFileSync(file, "utf8")) as BenchReport;
}

function compare(args: readonly string[]): number {
  const files = positionals(args);
  const [base, top] = files;
  if (files.length !== 2 || base === undefined || top === undefined) usage();

  console.log(`base: ${base}\ntop:  ${top}\n`);
  console.log(compareReports(readReport(base), readReport(top)));

  return 0;
}

function passthroughArgs(args: readonly string[], names: readonly string[] = PASSTHROUGH): string[] {
  const out: string[] = [];
  args.forEach((arg, i) => {
    const value = args[i + 1];
    if (names.includes(arg) && value !== undefined) out.push(arg, value);
  });

  return out;
}

function requestedScenes(args: readonly string[]): string[] {
  return args.flatMap((arg, i) => {
    const value = args[i + 1];

    return arg === "--scene" && value ? [value] : [];
  });
}

function buildRuntimeJs(): void {
  if (run(process.execPath, ["run", "--filter=creact", "build"]) === 0) return;

  console.error("[bench] building compiler/runtime-js failed");
  throw new BenchStopped("runtime-js build failed", 1);
}

async function buildScenes(exe: string, scenesRoot: string): Promise<void> {
  buildRuntimeJs();
  const shaders = path.join(path.dirname(exe), "shaders");
  for (const entry of sceneEntries()) {
    const outDir = path.join(scenesRoot, sceneName(entry));
    await buildScene(entry, outDir);
    copyShaders(shaders, path.join(outDir, "shaders"));
    console.log(`[bench] built ${sceneName(entry)}`);
  }
}

function addGzipSize(jsonFile: string, scenesRoot: string): void {
  const report = readReport(jsonFile);
  if (!report.startup) return;

  report.startup.bundleGzipBytes = gzipBytes(path.join(scenesRoot, "startup", "app.bundle.js"));
  writeFileSync(jsonFile, `${JSON.stringify(report, null, 2)}\n`);
  console.log(`bundle gzip size: ${(report.startup.bundleGzipBytes / 1024).toFixed(1)} KB`);
}

async function bench(args: readonly string[]): Promise<number> {
  const {exe, scenesRoot, jsonFile} = benchPaths(args, "bench.json");
  await buildScenes(exe, scenesRoot);

  const status = run(exe, [scenesRoot, "--json", jsonFile, ...passthroughArgs(args)]);
  if (existsSync(jsonFile)) {
    addGzipSize(jsonFile, scenesRoot);
    console.log(`results: ${jsonFile}`);
  }

  return status;
}

function memoryScenes(args: readonly string[]): string[] {
  const requested = requestedScenes(args);
  const all = sceneEntries().map(sceneName);

  return requested.length > 0 ? all.filter((name) => requested.includes(name)) : all;
}

function measureSceneMemory(args: readonly string[], exe: string, scenesRoot: string, sceneJson: string, scene: string): BenchReport | null {
  const benchArgs = [scenesRoot, "--memory-only", "--scene", scene, "--json", sceneJson];
  if (run(exe, [...benchArgs, ...passthroughArgs(args, MEMORY_PASSTHROUGH)]) !== 0) return null;

  return readReport(sceneJson);
}

async function benchMemory(args: readonly string[]): Promise<number> {
  const {exe, out, scenesRoot, jsonFile} = benchPaths(args, "memory.json");
  await buildScenes(exe, scenesRoot);

  const rows: MemoryRow[] = [];
  let driver = "";
  for (const scene of memoryScenes(args)) {
    const report = measureSceneMemory(args, exe, scenesRoot, path.join(out, `memory-${scene}.json`), scene);
    if (!report) return 1;

    driver = report.driver;
    rows.push(memoryRow(report));
  }

  const report = memoryReport(driver, rows);
  writeFileSync(jsonFile, `${JSON.stringify(report, null, 2)}\n`);
  console.log(`\n${formatMemoryReport(report)}results: ${jsonFile}`);

  return 0;
}

function benchCommand(args: readonly string[]): Promise<number> | number {
  if (flag(args, "compare")) return compare(args);

  return flag(args, "memory") ? benchMemory(args) : bench(args);
}

export default async function runBench(args: readonly string[]): Promise<number> {
  try {
    return await benchCommand(args);
  } catch (error) {
    if (error instanceof BenchStopped) return error.exitCode;
    throw error;
  }
}
