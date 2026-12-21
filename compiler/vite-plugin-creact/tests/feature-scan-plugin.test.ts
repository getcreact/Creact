import {describe, expect, test} from "bun:test";

import path from "node:path";

import {featureAnnouncement, featureScan, featureScanPlugin, SCANNED_FEATURES_GLOBAL} from "../src/bundle/feature-scan-plugin";
import type {CrFeaturesOptions} from "../src/bundle/types";
import {resolveOptions} from "../src/options";
import {RUNTIME_ENTRY} from "./support/vite-project";

const host = globalThis as Record<string, unknown>;

interface CrTransformResult {
  code: string;
}

type CrTransform = (code: string, id: string) => CrTransformResult | null;

function devTransform(features: CrFeaturesOptions = {}): CrTransform {
  const plugin = featureScanPlugin(resolveOptions({runtimeJsEntry: RUNTIME_ENTRY, features}), process.platform);
  (plugin.configResolved as unknown as (config: {root: string}) => void)({root: import.meta.dir});
  (plugin.buildStart as unknown as () => void)();

  return plugin.transform as unknown as CrTransform;
}

function scannedAfterRunning(code: string): string[] {
  new Function(code)();
  const scanned = host[SCANNED_FEATURES_GLOBAL] as Set<string>;
  delete host[SCANNED_FEATURES_GLOBAL];

  return [...scanned].sort();
}

describe("featureScan", () => {
  test("names the features a source mentions", () => {
    expect(featureScan({}).newlyNamed(`<dialog ref={box} />`).sort()).toEqual(["dialog", "dom"]);
  });

  test("names only the features a later source adds", () => {
    const scan = featureScan({});
    scan.newlyNamed(`<dialog ref={box} />`);

    expect(scan.newlyNamed(`<dialog title="x" />`)).toEqual(["tooltips"]);
    expect(scan.newlyNamed(`<dialog />`)).toEqual([]);
  });

  test("names included features from the start and excluded ones never", () => {
    const scan = featureScan({include: ["meters"], exclude: ["dialog"]});

    expect(scan.newlyNamed(`<dialog href="/x" />`).sort()).toEqual(["links", "meters"]);
  });
});

describe("featureAnnouncement", () => {
  test("creates the shared set when it is missing", () => {
    delete host[SCANNED_FEATURES_GLOBAL];

    expect(scannedAfterRunning(featureAnnouncement(["dialog", "dom"]))).toEqual(["dialog", "dom"]);
  });

  test("adds the names to the shared set that is already there", () => {
    host[SCANNED_FEATURES_GLOBAL] = new Set(["forms"]);

    expect(scannedAfterRunning(featureAnnouncement(["dialog"]))).toEqual(["dialog", "forms"]);
  });
});

describe("the dev feature scan", () => {
  test("only runs in the dev server", () => {
    expect(featureScanPlugin(resolveOptions({runtimeJsEntry: RUNTIME_ENTRY}), process.platform).apply).toBe("serve");
  });

  test("the first app module announces the scan even when it names nothing", () => {
    const transform = devTransform();

    expect(transform(`export const a = 1;`, "/app/main.tsx")?.code).toBe(`${featureAnnouncement([])}export const a = 1;`);
  });

  test("a later module announces the features it adds", () => {
    const transform = devTransform();
    transform(`export const a = 1;`, "/app/main.tsx");

    expect(transform(`const b = "dialog";`, "/app/modal.tsx")?.code).toBe(`${featureAnnouncement(["dialog"])}const b = "dialog";`);
  });

  test("a later module that adds nothing is left alone", () => {
    const transform = devTransform();
    transform(`const b = "dialog";`, "/app/main.tsx");

    expect(transform(`const c = "dialog";`, "/app/other.tsx")).toBeNull();
  });

  test("scans a module whose id carries a hash", () => {
    const transform = devTransform();

    expect(transform(`const b = "dialog";`, "/app/modal.tsx#section")?.code).toBe(`${featureAnnouncement(["dialog"])}const b = "dialog";`);
  });

  test.each([
    ["the runtime", path.join(path.dirname(RUNTIME_ENTRY), "reconciler", "root.ts"), `const dialog = ref;`],
    ["react", "/app/node_modules/react/index.js", `const dialog = ref;`],
    ["react prebundled by vite", "/app/node_modules/.vite/deps/react.js", `const dialog = ref;`],
    ["a stylesheet", "/app/main.css", `.dialog { ref: 1 }`],
  ])("skips %s", (_name, id, code) => {
    const transform = devTransform();
    transform(`export const a = 1;`, "/app/main.tsx");

    expect(transform(code, id)).toBeNull();
  });

  test("scans a third-party package", () => {
    const transform = devTransform();
    transform(`export const a = 1;`, "/app/main.tsx");

    expect(transform(`const dialog = ref;`, "/app/node_modules/ui-kit/index.js")?.code).toBe(`${featureAnnouncement(["dom", "dialog"])}const dialog = ref;`);
  });
});
