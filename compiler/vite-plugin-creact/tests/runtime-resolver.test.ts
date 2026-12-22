import {afterAll, describe, expect, test} from "bun:test";
import path from "node:path";
import type {Plugin} from "vite";

import {runtimeResolverPlugin} from "../src/runtime/resolver";
import {resolveOptions} from "../src/options";
import {REACT_DOM_BUILD, removeRuntimeBuilds, writeRuntimeBuild} from "./support/runtime-build";

afterAll(removeRuntimeBuilds);

type CrResolveId = (source: string) => string | null;

function resolverFor(entry: string): Plugin {
  return runtimeResolverPlugin(resolveOptions({runtimeJsEntry: entry}), process.cwd());
}

function resolveIdOf(entry: string): CrResolveId {
  const resolver = resolverFor(entry);
  (resolver.configResolved as (config: {root: string}) => void)({root: path.dirname(entry)});

  return resolver.resolveId as CrResolveId;
}

describe("runtimeResolverPlugin resolveId", () => {
  test("resolves the creact specifier to the runtime entry", () => {
    const entry = writeRuntimeBuild([]);

    expect(resolveIdOf(entry)("@getcreact/creact")).toBe(entry);
  });

  test("resolves the configured runtimeJsEntry to itself", () => {
    const entry = writeRuntimeBuild([]);

    expect(resolveIdOf(entry)(entry)).toBe(entry);
  });

  test("resolves the jsx runtime beside the entry", () => {
    const entry = writeRuntimeBuild(["jsx-runtime.js"]);

    expect(resolveIdOf(entry)("@getcreact/creact/jsx-runtime")).toBe(path.join(path.dirname(entry), "jsx-runtime.js"));
  });

  test("does not resolve a jsx runtime the build lacks", () => {
    expect(resolveIdOf(writeRuntimeBuild(["jsx-runtime.js"]))("@getcreact/creact/jsx-dev-runtime")).toBeNull();
  });

  test.each([
    ["react-dom", "index.js"],
    ["react-dom/client", "client.js"],
  ])("resolves %s to creact's copy", (specifier, file) => {
    const entry = writeRuntimeBuild(["react-dom/index.js", "react-dom/client.js"]);

    expect(resolveIdOf(entry)(specifier)).toBe(path.join(path.dirname(entry), "react-dom", file));
  });

  test.each(["react-dom/server", "react-dom/test-utils"])("does not resolve %s when the build lacks it", (specifier) => {
    expect(resolveIdOf(writeRuntimeBuild(["react-dom/index.js", "react-dom/client.js"]))(specifier)).toBeNull();
  });

  test.each(["constructor", "valueOf"])("does not resolve %s inherited from Object.prototype", (specifier) => {
    expect(resolveIdOf(writeRuntimeBuild(REACT_DOM_BUILD))(specifier)).toBeNull();
  });

  test.each(["react-dom", "@getcreact/creact"])("resolves nothing for %s before the config is resolved", (specifier) => {
    const resolveId = resolverFor(writeRuntimeBuild(REACT_DOM_BUILD)).resolveId as CrResolveId;

    expect(resolveId(specifier)).toBeNull();
  });
});
