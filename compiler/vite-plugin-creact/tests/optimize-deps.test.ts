import {afterAll, describe, expect, test} from "bun:test";

import {jsxRuntimeSpecifiers, reactDomSpecifiers} from "../src/runtime/resolver";
import {REACT_DOM_BUILD, removeRuntimeBuilds, runConfigHooks, writeRuntimeBuild} from "./support/runtime-build";

const JSX_RUNTIME_BUILD = ["jsx-runtime.js", "jsx-dev-runtime.js"];

const REACT_COMMONJS = ["react", "react/jsx-runtime", "react/jsx-dev-runtime", "react-reconciler", "react-reconciler/constants.js"];

const CREACT_JSX_RUNTIMES = ["@getcreact/creact/jsx-runtime", "@getcreact/creact/jsx-dev-runtime"];

afterAll(removeRuntimeBuilds);

function includeFor(files: readonly string[], config = {}): string[] | undefined {
  return runConfigHooks(config, {runtimeJsEntry: writeRuntimeBuild(files)}).optimizeDeps?.include;
}

function excludeFor(files: readonly string[], config = {}): string[] | undefined {
  return runConfigHooks(config, {runtimeJsEntry: writeRuntimeBuild(files)}).optimizeDeps?.exclude;
}

describe("optimizeDeps.include injection", () => {
  test("pre-bundles the creact jsx runtimes and react's CommonJS modules", () => {
    expect(includeFor(JSX_RUNTIME_BUILD)).toEqual([...CREACT_JSX_RUNTIMES, ...REACT_COMMONJS]);
  });

  test("appends to the app's own include list without repeating entries", () => {
    expect(includeFor(JSX_RUNTIME_BUILD, {optimizeDeps: {include: ["lodash-es", "react"]}})).toEqual([
      "lodash-es",
      "react",
      ...CREACT_JSX_RUNTIMES,
      "react/jsx-runtime",
      "react/jsx-dev-runtime",
      "react-reconciler",
      "react-reconciler/constants.js",
    ]);
  });

  test("leaves other optimizeDeps options alone", () => {
    expect(runConfigHooks({optimizeDeps: {force: true}}).optimizeDeps?.force).toBe(true);
  });

  test("adds nothing twice when the hook runs again", () => {
    const options = {runtimeJsEntry: writeRuntimeBuild(JSX_RUNTIME_BUILD)};
    const config = runConfigHooks(runConfigHooks({}, options), options);

    expect(config.optimizeDeps?.include).toEqual([...CREACT_JSX_RUNTIMES, ...REACT_COMMONJS]);
  });

  test("adds no creact jsx runtimes when the app chose another import source", () => {
    expect(includeFor(JSX_RUNTIME_BUILD, {esbuild: {jsxImportSource: "preact"}})).toEqual(REACT_COMMONJS);
  });

  test("adds no creact jsx runtimes when esbuild is disabled", () => {
    expect(includeFor(JSX_RUNTIME_BUILD, {esbuild: false})).toEqual(REACT_COMMONJS);
  });
});

describe("optimizeDeps.exclude injection", () => {
  test("excludes creact and creact/web so the browser host shares one runtime copy", () => {
    expect(excludeFor([], {optimizeDeps: {exclude: ["lodash-es", "@getcreact/creact"]}})).toEqual(["lodash-es", "@getcreact/creact", "@getcreact/creact/web"]);
  });

  test("excludes the react-dom entries the runtime build ships", () => {
    expect(excludeFor(REACT_DOM_BUILD)).toEqual(["@getcreact/creact", "@getcreact/creact/web", "react-dom", "react-dom/client", "react-dom/server"]);
  });

  test("leaves a react-dom entry the runtime build lacks to pre-bundling", () => {
    expect(excludeFor(["react-dom/index.js"])).toEqual(["@getcreact/creact", "@getcreact/creact/web", "react-dom"]);
  });
});

describe("jsxRuntimeSpecifiers", () => {
  test("lists the jsx runtimes beside the resolved entry", () => {
    expect(jsxRuntimeSpecifiers("@getcreact/creact", writeRuntimeBuild(JSX_RUNTIME_BUILD))).toEqual(CREACT_JSX_RUNTIMES);
  });

  test("skips a jsx runtime a custom runtimeJsEntry does not ship", () => {
    expect(jsxRuntimeSpecifiers("@getcreact/creact", writeRuntimeBuild(["jsx-runtime.js"]))).toEqual(["@getcreact/creact/jsx-runtime"]);
  });

  test("falls back to the package specifiers when the entry does not resolve", () => {
    expect(jsxRuntimeSpecifiers("@getcreact/creact", null)).toEqual(CREACT_JSX_RUNTIMES);
  });

  test("lists nothing for another import source", () => {
    expect(jsxRuntimeSpecifiers("preact", null)).toEqual([]);
  });
});

describe("reactDomSpecifiers", () => {
  test("lists every react-dom entry beside the resolved entry", () => {
    expect(reactDomSpecifiers(writeRuntimeBuild(REACT_DOM_BUILD))).toEqual(["react-dom", "react-dom/client", "react-dom/server"]);
  });

  test("lists only the react-dom entries the build ships", () => {
    expect(reactDomSpecifiers(writeRuntimeBuild(["react-dom/client.js"]))).toEqual(["react-dom/client"]);
  });

  test("lists nothing for a build without react-dom", () => {
    expect(reactDomSpecifiers(writeRuntimeBuild([]))).toEqual([]);
  });

  test("lists nothing when the entry does not resolve", () => {
    expect(reactDomSpecifiers(null)).toEqual([]);
  });
});
