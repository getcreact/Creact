import {afterAll, beforeAll, describe, expect, test} from "bun:test";
import {existsSync, readFileSync} from "node:fs";
import path from "node:path";

import {buildAppBundle} from "../src/bundle/build";
import type {CrBuildAppBundleResult} from "../src/bundle/types";
import {createAccumulator} from "./support/extract";
import {RUNTIME_ENTRY, removeProject, withProject, writeProject} from "./support/vite-project";

const FIXTURE_APP = path.join(__dirname, "fixtures", "app");
const FIXTURE_CSS_PATH = path.join(FIXTURE_APP, "App.css");

describe("StyleAccumulator on the fixture app", () => {
  test("extracts classes, variants and shorthands from App.css", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(readFileSync(FIXTURE_CSS_PATH, "utf8"), FIXTURE_CSS_PATH);

    expect(accumulator.snapshot()).toEqual({
      root: {width: "100%", height: "100%", backgroundColor: "#111827", _rank: 1},
      title: {color: "#f8fafc", fontSize: 28, _rank: 2},
      button: {backgroundColor: "#3b82f6", paddingY: 12, paddingX: 20, borderRadius: 8, _rank: 3},
      "button-label": {color: "#ffffff", fontSize: 18, _rank: 4},
      "button:hover": {backgroundColor: "#2563eb", _rank: 5},
      "button:active": {backgroundColor: "#1d4ed8", _rank: 6},
    });
  });

  test("re-ingesting the same id replaces that file's contribution", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(".foo { width: 10px; }", FIXTURE_CSS_PATH);
    accumulator.ingest(".bar { width: 20px; }", FIXTURE_CSS_PATH);

    expect(accumulator.snapshot()).toEqual({bar: {width: 20}});
  });

  test("re-ingesting one file keeps the other files' contributions", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(".keep { width: 5px; }", path.join(FIXTURE_APP, "Other.css"));
    accumulator.ingest(".drop { width: 10px; }", FIXTURE_CSS_PATH);
    accumulator.ingest(".added { width: 20px; }", FIXTURE_CSS_PATH);

    expect(accumulator.snapshot()).toEqual({keep: {width: 5, _rank: 1}, added: {width: 20, _rank: 2}});
  });
});

describe("buildAppBundle in development mode", () => {
  let outDir = "";
  let result: CrBuildAppBundleResult;
  let code = "";

  beforeAll(async () => {
    outDir = writeProject({});
    result = await buildAppBundle({entry: path.join(FIXTURE_APP, "main.tsx"), outDir, mode: "development", cwd: FIXTURE_APP});
    code = readFileSync(result.bundlePath, "utf8");
  }, 30_000);

  afterAll(() => removeProject(outDir));

  test("writes a linked sourcemap next to the bundle", () => {
    expect(result.sourcemapPath).toBe(`${result.bundlePath}.map`);
    expect(existsSync(`${result.bundlePath}.map`)).toBe(true);
  });

  test("bundles the creact runtime instead of importing it", () => {
    expect(code).toContain("createRoot");
    expect(code).not.toContain("@getcreact/creact/jsx-runtime");
    expect(code).not.toMatch(/from\s+"creact\//);
  });

  test("does not pull in react-dom or DOM calls", () => {
    expect(code).not.toMatch(/react-dom[\\/]cjs/);
    expect(code).not.toMatch(/\bdocument\.(createElement|getElementById)\((?!['`])/);
  });
});

describe("buildAppBundle in production mode", () => {
  test("skips the sourcemap", async () => {
    const source = `import {createRoot} from "@getcreact/creact";\nexport const root = createRoot();\nroot.render({type: "box"});\n`;
    await withProject({"entry.js": source}, async (dir) => {
      const result = await buildAppBundle({entry: path.join(dir, "entry.js"), outDir: path.join(dir, "dist"), mode: "production", runtimeJsEntry: RUNTIME_ENTRY});

      expect(result.sourcemapPath).toBeNull();
      expect(existsSync(result.bundlePath)).toBe(true);
      expect(existsSync(`${result.bundlePath}.map`)).toBe(false);
    });
  }, 30_000);
});
