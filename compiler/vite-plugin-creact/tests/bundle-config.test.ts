import {describe, expect, test} from "bun:test";
import type {UserConfig} from "vite";

import {bundleConfigPlugin} from "../src/bundle/config-plugin";
import {resolveOptions} from "../src/options";
import type {CrPluginOptions} from "../src/types";

const MAIN_MODULE = "/app/src/main.tsx";

function importMetaWarnings(code: string, id = MAIN_MODULE): string[] {
  const plugin = bundleConfigPlugin(resolveOptions(undefined));
  const warnings: string[] = [];
  const transform = plugin.transform as (this: {warn: (message: string) => void}, code: string, id: string) => unknown;
  transform.call({warn: (message: string) => warnings.push(message)}, code, id);

  return warnings;
}

function importMetaWarning(usage: string, id = MAIN_MODULE): string {
  return `[creact] '${usage}' is not available in the QuickJS runtime. Use a bridge query or build-time constant instead. (${id})`;
}

function definesFor(options: CrPluginOptions | undefined): Record<string, string> {
  const plugin = bundleConfigPlugin(resolveOptions(options));
  const config = plugin.config as (user: UserConfig, env: {mode: string}) => UserConfig;

  return (config({}, {mode: "development"}).define ?? {}) as Record<string, string>;
}

describe("bundleConfigPlugin import.meta check", () => {
  test("does not warn about the CREACT_ASSETS_BASE the plugin defines itself", () => {
    expect(importMetaWarnings("const base = import.meta.env.CREACT_ASSETS_BASE;")).toEqual([]);
  });

  test("warns about other import.meta.env reads", () => {
    expect(importMetaWarnings("const mode = import.meta.env.MODE;")).toEqual([importMetaWarning("import.meta.env")]);
  });

  test("warns about import.meta.url", () => {
    expect(importMetaWarnings("const u = import.meta.url;")).toEqual([importMetaWarning("import.meta.url")]);
  });

  test.each(["/app/a.mts", "/app/a.cjs?v=1", "/app/a.ts?import", "/app/a.tsx#x"])("checks the script module %s", (id) => {
    expect(importMetaWarnings("const u = import.meta.url;", id)).toEqual([importMetaWarning("import.meta.url", id)]);
  });

  test.each(["/app/a.css?x.ts", "/app/a.json", "/app/node_modules/x/index.js"])("skips %s", (id) => {
    expect(importMetaWarnings("const u = import.meta.url;", id)).toEqual([]);
  });

  test("warns once per file when CREACT_ASSETS_BASE precedes a forbidden use", () => {
    const code = "const b = import.meta.env.CREACT_ASSETS_BASE;\nconst u = import.meta.url;";

    expect(importMetaWarnings(code)).toEqual([importMetaWarning("import.meta.url")]);
  });
});

describe("bundleConfigPlugin defines", () => {
  test("lists browser-layout as an installed native module by default", () => {
    expect(definesFor(undefined).__CREACT_MODULES__).toBe('["browser-layout"]');
  });

  test("lists no native modules when browserLayout is off", () => {
    expect(definesFor({browserLayout: false}).__CREACT_MODULES__).toBe("[]");
  });

  test("defines the assets base next to the native modules", () => {
    expect(definesFor({browserLayout: false})["import.meta.env.CREACT_ASSETS_BASE"]).toBe('"/ui"');
  });
});
