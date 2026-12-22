import {describe, expect, test} from "bun:test";

import vm from "node:vm";

import type {CrBuildAppBundleOptions} from "../src/bundle/types";
import type {CrOnDemandGlobal} from "../src/bundle/on-demand-globals";
import {esbuildBundle} from "./support/app-bundle";
import {markersIn, viteBundleCode} from "./support/on-demand-build";
import {type CrWebGlobalGate, WEB_GLOBAL_GATES, WEB_GLOBAL_NAMES} from "./support/web-global-gates";

const PREAMBLE = `import {createRoot} from "@getcreact/creact";\nexport const root = createRoot;\n`;

const GATE_NAMES = Object.keys(WEB_GLOBAL_GATES) as readonly CrWebGlobalGate[];

const VITE_MARKERS = {
  url: "Invalid URL",
  encoding: "The encoding label provided",
  structuredclone: "could not be cloned",
  console: "Assertion failed",
};

function fakePlatform(): Record<string, unknown> {
  return {
    getRandomValues: (view: Uint8Array) => view.fill(7),
    storageLoad: () => null,
    storageSave: () => {},
    storagePersistent: () => false,
    openUrl: () => true,
    httpAvailable: () => false,
    webSocketAvailable: () => false,
    hardwareConcurrency: () => 4,
    version: "test",
  };
}

function engineContext(): vm.Context {
  const sandbox: Record<string, unknown> = {
    console: {log: () => {}, warn: () => {}, error: () => {}},
    setTimeout,
    clearTimeout,
    __cr_native: {},
    __cr_platform: fakePlatform(),
  };
  sandbox.window = sandbox;

  return vm.createContext(sandbox);
}

function isInstalled(context: vm.Context, name: string): boolean {
  try {
    return vm.runInContext(`typeof ${name}`, context) !== "undefined";
  } catch {
    return false;
  }
}

function installedIn(context: vm.Context, names: readonly string[]): string[] {
  return names.filter((name) => isInstalled(context, name));
}

const ENGINE_BUILTINS = new Set(
  installedIn(
    engineContext(),
    GATE_NAMES.flatMap((gate) => WEB_GLOBAL_NAMES[gate]),
  ),
);

function installedGates(context: vm.Context): string[] {
  return GATE_NAMES.filter((gate) => {
    const names = WEB_GLOBAL_NAMES[gate].filter((name) => !ENGINE_BUILTINS.has(name));

    return names.length > 0 && installedIn(context, names).length === names.length;
  });
}

function bundle(source: string, options: Partial<CrBuildAppBundleOptions> = {}): Promise<string> {
  return esbuildBundle(source, {esbuild: {format: "iife"}, ...options});
}

async function run(source: string, options: Partial<CrBuildAppBundleOptions> = {}): Promise<vm.Context> {
  const context = engineContext();
  vm.runInContext(await bundle(source, options), context);

  return context;
}

describe("every web global is pay-for-use in buildAppBundle", () => {
  test("the test engine starts without the gated globals", () => {
    const testable = GATE_NAMES.filter((gate) => WEB_GLOBAL_NAMES[gate].some((name) => !ENGINE_BUILTINS.has(name)));

    expect(testable).toEqual([...GATE_NAMES]);
  });

  test("an app that uses none of them installs none of them", async () => {
    expect(installedGates(await run(PREAMBLE))).toEqual([]);
  }, 30_000);

  test.each([...GATE_NAMES])(
    "an app that uses %s gets a working %s",
    async (gate) => {
      const context = await run(`${PREAMBLE}${WEB_GLOBAL_GATES[gate].use}\n`);

      expect(installedGates(context)).toContain(gate);
      expect(vm.runInContext(WEB_GLOBAL_GATES[gate].probe, context)).toEqual(WEB_GLOBAL_GATES[gate].expected);
    },
    30_000,
  );

  test("a global is only installed with the gate that owns it", async () => {
    const context = await run(`${PREAMBLE}${WEB_GLOBAL_GATES.base64.use}\n`);

    expect(installedGates(context)).toEqual(["base64"]);
  }, 30_000);

  test("an included global is installed without a use", async () => {
    const context = await run(PREAMBLE, {globals: {include: ["url", "encoding"]}});

    expect(installedGates(context)).toEqual(["encoding", "url"]);
  }, 30_000);

  test("an excluded global stays out even when used", async () => {
    const source = `${PREAMBLE}globalThis.hasUrl = typeof URL;\n${WEB_GLOBAL_GATES.base64.use}\n`;
    const context = await run(source, {globals: {exclude: ["url"]}});

    expect(installedGates(context)).toEqual(["base64"]);
  }, 30_000);

  test("a development bundle formats console output", async () => {
    const context = await run(PREAMBLE, {mode: "development"});

    expect(installedGates(context)).toEqual(["console"]);
  }, 30_000);

  test("an unknown global name is rejected", async () => {
    const globals = {include: ["urls" as CrOnDemandGlobal]};

    await expect(bundle(PREAMBLE, {globals})).rejects.toThrow('[creact] globals lists "urls".');
  });
});

describe("every web global is pay-for-use in the vite build", () => {
  test("an app that uses none of them gets none of them", async () => {
    expect(markersIn(await viteBundleCode({"main.ts": PREAMBLE}), VITE_MARKERS)).toEqual([]);
  }, 30_000);

  test("an app that uses URL and TextEncoder gets those", async () => {
    const main = `${PREAMBLE}${WEB_GLOBAL_GATES.url.use}\n${WEB_GLOBAL_GATES.encoding.use}\n`;

    expect(markersIn(await viteBundleCode({"main.ts": main}), VITE_MARKERS)).toEqual(["encoding", "url"]);
  }, 30_000);

  test("included and excluded globals override detection", async () => {
    const main = `${PREAMBLE}${WEB_GLOBAL_GATES.url.use}\n`;
    const code = await viteBundleCode({"main.ts": main}, {globals: {include: ["console"], exclude: ["url"]}});

    expect(markersIn(code, VITE_MARKERS)).toEqual(["console"]);
  }, 30_000);
});
