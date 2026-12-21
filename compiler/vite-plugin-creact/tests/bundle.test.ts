import {afterAll, describe, expect, test} from "bun:test";
import {mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync} from "node:fs";
import {tmpdir} from "node:os";
import path from "node:path";

import {buildAppBundle} from "../src/bundle/build";
import type {CrBuildAppBundleOptions} from "../src/bundle/types";

const FIXTURE_ENTRY = path.join(import.meta.dir, "fixtures", "app", "main.tsx");

const RUNTIME_ENTRY = path.resolve(import.meta.dir, "..", "..", "runtime-js", "dist", "index.js");

const BARE_RUNTIME = {"index.js": "export {};\n", "globals/setup.js": ""};

const SVG_ENTRY = 'globalThis.icon = {type: "svg", markup: "<svg viewBox=\'0 0 1 1\'/>"};\n';

const scratchDirs: string[] = [];

afterAll(() => {
  for (const dir of scratchDirs) rmSync(dir, {recursive: true, force: true});
});

function scratchDir(): string {
  const dir = mkdtempSync(path.join(tmpdir(), "creact-bundle-"));
  scratchDirs.push(dir);

  return dir;
}

function writeEntry(dir: string, source: string): string {
  const entry = path.join(dir, "entry.jsx");
  writeFileSync(entry, source);

  return entry;
}

function writeRuntimeBuild(dir: string, files: Record<string, string>): string {
  for (const [file, source] of Object.entries(files)) {
    const target = path.join(dir, "runtime", file);
    mkdirSync(path.dirname(target), {recursive: true});
    writeFileSync(target, source);
  }

  return path.join(dir, "runtime", "index.js");
}

async function bundledCode(source: string, options: Partial<CrBuildAppBundleOptions> = {}): Promise<string> {
  const dir = scratchDir();
  const result = await buildAppBundle({entry: writeEntry(dir, source), outDir: path.join(dir, "dist"), runtimeJsEntry: RUNTIME_ENTRY, ...options});

  return readFileSync(result.bundlePath, "utf8");
}

async function manifestOf(source: string, options: Partial<CrBuildAppBundleOptions> = {}): Promise<unknown> {
  const dir = scratchDir();
  const runtimeJsEntry = writeRuntimeBuild(dir, BARE_RUNTIME);
  const result = await buildAppBundle({entry: writeEntry(dir, source), outDir: path.join(dir, "dist"), runtimeJsEntry, ...options});

  return JSON.parse(readFileSync(result.modulesManifestPath, "utf8"));
}

describe("buildAppBundle", () => {
  test("keeps the license headers of bundled dependencies", async () => {
    const result = await buildAppBundle({entry: FIXTURE_ENTRY, outDir: scratchDir()});

    expect(readFileSync(result.bundlePath, "utf8")).toContain("@license React");
  }, 30_000);

  test("defines CREACT_ASSETS_BASE from the assetsBase option", async () => {
    const code = await bundledCode("globalThis.base = import.meta.env.CREACT_ASSETS_BASE;\n", {assetsBase: "/game-ui"});

    expect(code).toContain(`globalThis.base = "/game-ui";`);
  }, 30_000);

  test("compiles JSX against creact's jsx runtime without a tsconfig", async () => {
    const code = await bundledCode(`import {createRoot} from "@getcreact/creact";\ncreateRoot().render(<box />);\n`);

    expect(code).toMatch(/runtime-js\/dist\/jsx-runtime\.js/);
  }, 30_000);

  test("resolves react-dom to the copy beside the runtime entry", async () => {
    const dir = scratchDir();
    const runtimeJsEntry = writeRuntimeBuild(dir, {...BARE_RUNTIME, "react-dom/index.js": `export const origin = "the copy beside the entry";\n`});
    const code = await bundledCode(`import {origin} from "react-dom";\nglobalThis.origin = origin;\n`, {runtimeJsEntry});

    expect(code).toContain("the copy beside the entry");
  }, 30_000);

  test("writes creact-modules.json beside the bundle", async () => {
    const dir = scratchDir();
    const runtimeJsEntry = writeRuntimeBuild(dir, BARE_RUNTIME);
    const result = await buildAppBundle({entry: writeEntry(dir, "globalThis.app = 1;\n"), outDir: path.join(dir, "dist"), runtimeJsEntry});

    expect(result.modulesManifestPath).toBe(path.join(dir, "dist", "creact-modules.json"));
  }, 30_000);

  test("lists browser-layout in creact-modules.json by default", async () => {
    expect(await manifestOf("globalThis.app = 1;\n")).toEqual({version: 1, modules: ["browser-layout"]});
  }, 30_000);

  test("lists no modules in creact-modules.json when browserLayout is off", async () => {
    expect(await manifestOf("globalThis.app = 1;\n", {browserLayout: false})).toEqual({version: 1, modules: []});
  }, 30_000);

  test("lists svg-raster in creact-modules.json when the app draws svg", async () => {
    expect(await manifestOf(SVG_ENTRY)).toEqual({version: 1, modules: ["browser-layout", "svg-raster"]});
  }, 30_000);

  test("leaves svg-raster out of creact-modules.json when the svg feature is excluded", async () => {
    expect(await manifestOf(SVG_ENTRY, {features: {exclude: ["svg"]}})).toEqual({version: 1, modules: ["browser-layout"]});
  }, 30_000);

  test("throws when the creact runtime cannot be resolved", async () => {
    const dir = scratchDir();
    const entry = writeEntry(dir, `import {createRoot} from "@getcreact/creact";\ncreateRoot();\n`);

    await expect(buildAppBundle({entry, outDir: path.join(dir, "dist")})).rejects.toThrow(/could not resolve the creact runtime/);
  }, 30_000);
});
