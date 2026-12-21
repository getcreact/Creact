import {copyFileSync, existsSync, mkdirSync, readdirSync, readFileSync} from "node:fs";
import path from "node:path";
import {gzipSync} from "node:zlib";
import {build} from "vite";

import creact from "../../compiler/vite-plugin-creact/src/index";
import {repoRoot} from "../system/process.js";

const SCENES_SOURCE = path.join(repoRoot, "runtime", "bench", "scenes");

const RUNTIME_ENTRY = path.join(repoRoot, "compiler", "runtime-js", "dist", "index.js");

export function sceneEntries(): string[] {
  return readdirSync(SCENES_SOURCE)
    .filter((name) => name.endsWith(".tsx"))
    .sort()
    .map((name) => path.join(SCENES_SOURCE, name));
}

export function sceneName(entry: string): string {
  return path.basename(entry, path.extname(entry));
}

export async function buildScene(entry: string, outDir: string): Promise<void> {
  await build({
    root: path.dirname(entry),
    configFile: false,
    logLevel: "warn",
    mode: "production",
    plugins: [creact({runtimeJsEntry: RUNTIME_ENTRY})],
    build: {outDir, emptyOutDir: true, rollupOptions: {input: entry}},
  });
}

export function copyShaders(fromDir: string, toDir: string): void {
  if (!existsSync(fromDir)) return;

  mkdirSync(toDir, {recursive: true});
  const files = readdirSync(fromDir);
  for (const file of files) copyFileSync(path.join(fromDir, file), path.join(toDir, file));
}

export function gzipBytes(file: string): number {
  return gzipSync(readFileSync(file)).byteLength;
}
