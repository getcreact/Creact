import {readFile, writeFile} from "node:fs/promises";
import path from "node:path";
import {type BuildOptions, build} from "esbuild";

import {DEFAULT_OPTIONS} from "../options.js";
import {JSX_IMPORT_SOURCE, resolveRuntimeEntryOrThrow} from "../runtime/entry.js";
import {onDemandEsbuildPlugin, runtimeResolverEsbuildPlugin} from "./esbuild-plugins.js";
import {moduleManifestSource, nativeModules} from "./native-modules.js";
import {STYLE_FEATURES, validateFeaturesOptions} from "./on-demand-features.js";
import {globalsSetupPath, validateGlobalsOptions} from "./on-demand-globals.js";
import {onDemandModules, onDemandSelection} from "./on-demand-selection.js";
import {BUNDLE_FILE_NAME, bundleDefines, MODULES_FILE_NAME} from "./output.js";
import type {CrBuildAppBundleOptions, CrBuildAppBundleResult, CrOnDemandModules, CrOnDemandSelection} from "./types.js";

async function usesRuntime(buildOptions: BuildOptions, modules: CrOnDemandModules, selection: CrOnDemandSelection): Promise<boolean> {
  let reachesRuntime = false;
  const visit = async (file: string): Promise<void> => {
    if (modules.isRuntime(file)) reachesRuntime = true;
    else selection.scan(await readFile(file, "utf8"), file);
  };
  await build({
    ...buildOptions,
    write: false,
    sourcemap: false,
    metafile: false,
    plugins: [onDemandEsbuildPlugin(modules, () => false, visit), ...(buildOptions.plugins ?? [])],
  });

  return reachesRuntime;
}

function baseBuildOptions(options: CrBuildAppBundleOptions, bundlePath: string, runtimeJsEntry: string, runtimeEntry: string): BuildOptions {
  const isProd = options.mode === "production";

  return {
    entryPoints: [path.resolve(options.entry)],
    outfile: bundlePath,
    bundle: true,
    format: "esm",
    target: options.target ?? DEFAULT_OPTIONS.target,
    platform: "neutral",
    mainFields: ["module", "main"],
    conditions: ["import", "default"],
    sourcemap: isProd ? false : "linked",
    minify: false,
    treeShaking: true,
    metafile: false,
    legalComments: "eof",
    define: bundleDefines(isProd, options.assetsBase ?? DEFAULT_OPTIONS.assetsBase),
    plugins: [runtimeResolverEsbuildPlugin(runtimeJsEntry, runtimeEntry)],
    loader: {
      ".js": "jsx",
      ".jsx": "jsx",
      ".ts": "tsx",
      ".tsx": "tsx",
      ".css": "empty",
    },
    jsx: "automatic",
    jsxImportSource: JSX_IMPORT_SOURCE,
    write: true,
    logLevel: "silent",
  };
}

function mergeBuildOptions(base: BuildOptions, overrides: Partial<BuildOptions> = {}): BuildOptions {
  return {
    ...base,
    ...overrides,
    define: {...base.define, ...overrides.define},
    plugins: [...(base.plugins ?? []), ...(overrides.plugins ?? [])],
  };
}

function bundleSelection(options: CrBuildAppBundleOptions): CrOnDemandSelection {
  const globals = options.globals ?? {};
  const features = options.features ?? {};
  validateGlobalsOptions(globals);
  validateFeaturesOptions(features);
  const selection = onDemandSelection(globals, options.mode === "production", features);
  selection.require(STYLE_FEATURES);

  return selection;
}

async function writeModulesManifest(options: CrBuildAppBundleOptions, bundlePath: string, selection: CrOnDemandSelection): Promise<string> {
  const modulesManifestPath = path.join(path.dirname(bundlePath), MODULES_FILE_NAME);
  const browserLayout = options.browserLayout ?? DEFAULT_OPTIONS.browserLayout;
  await writeFile(modulesManifestPath, moduleManifestSource(nativeModules({browserLayout}, selection.keeps)));

  return modulesManifestPath;
}

export async function buildAppBundle(options: CrBuildAppBundleOptions): Promise<CrBuildAppBundleResult> {
  const runtimeJsEntry = options.runtimeJsEntry ?? DEFAULT_OPTIONS.runtimeJsEntry;
  const fromDir = path.resolve(options.cwd ?? path.dirname(path.resolve(options.entry)));
  const runtimeEntry = resolveRuntimeEntryOrThrow(runtimeJsEntry, fromDir);
  const bundlePath = path.join(path.resolve(options.outDir), BUNDLE_FILE_NAME);
  const buildOptions = mergeBuildOptions(baseBuildOptions(options, bundlePath, runtimeJsEntry, runtimeEntry), options.esbuild);
  const modules = onDemandModules(runtimeEntry, process.platform);
  const selection = bundleSelection(options);
  const setup = (await usesRuntime(buildOptions, modules, selection)) ? [globalsSetupPath(runtimeEntry)] : [];

  await build({
    ...buildOptions,
    inject: [...setup, ...(buildOptions.inject ?? [])],
    plugins: [onDemandEsbuildPlugin(modules, selection.keeps), ...(buildOptions.plugins ?? [])],
  });

  return {
    bundlePath,
    sourcemapPath: options.mode === "production" ? null : `${bundlePath}.map`,
    modulesManifestPath: await writeModulesManifest(options, bundlePath, selection),
  };
}
