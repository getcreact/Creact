import {describe, expect, test} from "bun:test";

import type {Plugin} from "vite";

import {featureModules, moduleManifestSource, modulesDefine, nativeModules, optionModules} from "../src/bundle/native-modules";
import nativeModulesManifestPlugin from "../src/bundle/native-modules-plugin";
import type {CrFeatureUsage} from "../src/bundle/types";
import {resolveOptions} from "../src/options";
import type {CrPluginOptions} from "../src/types";

interface CrEmittedAsset {
  type: string;
  fileName: string;
  source: string;
}

const noFeatures: CrFeatureUsage = {uses: () => false};

const svgUsage: CrFeatureUsage = {uses: (feature) => feature === "svg"};

function emittedBy(opts: CrPluginOptions | undefined, usage = noFeatures): CrEmittedAsset[] {
  const emitted: CrEmittedAsset[] = [];
  const plugin: Plugin = nativeModulesManifestPlugin(resolveOptions(opts), usage);
  const generateBundle = plugin.generateBundle as (this: {emitFile: (file: CrEmittedAsset) => string}) => void;
  const emitFile = (file: CrEmittedAsset): string => {
    emitted.push(file);

    return file.fileName;
  };
  generateBundle.call({emitFile});

  return emitted;
}

function manifestAsset(source: string): CrEmittedAsset {
  return {type: "asset", fileName: "creact-modules.json", source};
}

describe("optionModules", () => {
  test("browserLayout installs the browser-layout module", () => {
    expect(optionModules({browserLayout: true})).toEqual(["browser-layout"]);
  });

  test("no browserLayout installs nothing", () => {
    expect(optionModules({browserLayout: false})).toEqual([]);
  });
});

describe("featureModules", () => {
  test("an app that uses svg needs the svg-raster module", () => {
    expect(featureModules((feature) => feature === "svg")).toEqual(["svg-raster"]);
  });

  test("other features need no module", () => {
    expect(featureModules((feature) => feature === "forms")).toEqual([]);
  });
});

describe("nativeModules", () => {
  test("lists the option modules before the feature modules", () => {
    expect(nativeModules({browserLayout: true}, (feature) => feature === "svg")).toEqual(["browser-layout", "svg-raster"]);
  });

  test("is empty without options or features", () => {
    expect(nativeModules({browserLayout: false}, () => false)).toEqual([]);
  });
});

describe("the module manifest", () => {
  test("the define carries the module list as a JSON array", () => {
    expect(modulesDefine(["browser-layout"])).toEqual({__CREACT_MODULES__: '["browser-layout"]'});
  });

  test("names its version and the modules as indented JSON with a final newline", () => {
    expect(moduleManifestSource(["browser-layout"])).toBe(`{\n  "version": 1,\n  "modules": [\n    "browser-layout"\n  ]\n}\n`);
  });

  test("the build emits creact-modules.json from the default options", () => {
    expect(emittedBy(undefined)).toEqual([manifestAsset(moduleManifestSource(["browser-layout"]))]);
  });

  test("the build emits an empty list without browserLayout", () => {
    expect(emittedBy({browserLayout: false})).toEqual([manifestAsset(moduleManifestSource([]))]);
  });

  test("the emitted manifest follows the features the build found", () => {
    expect(emittedBy(undefined, svgUsage)).toEqual([manifestAsset(moduleManifestSource(["browser-layout", "svg-raster"]))]);
  });

  test("is only written by builds", () => {
    expect(nativeModulesManifestPlugin(resolveOptions(undefined), noFeatures).apply).toBe("build");
  });
});
