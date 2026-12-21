import {describe, expect, test} from "bun:test";

import {runConfigHooks} from "./support/runtime-build";

describe("esbuild.jsxImportSource injection", () => {
  test("points the automatic runtime at creact on a bare config", () => {
    expect(runConfigHooks({}).esbuild).toEqual({jsx: "automatic", jsxImportSource: "@getcreact/creact"});
  });

  test("keeps the jsxImportSource the app already chose", () => {
    expect(runConfigHooks({esbuild: {jsxImportSource: "preact"}}).esbuild).toEqual({jsx: "automatic", jsxImportSource: "preact"});
  });

  test("leaves other esbuild options alone", () => {
    expect(runConfigHooks({esbuild: {target: "es2018"}}).esbuild).toEqual({target: "es2018", jsx: "automatic", jsxImportSource: "@getcreact/creact"});
  });

  test("leaves esbuild: false disabled", () => {
    expect(runConfigHooks({esbuild: false}).esbuild).toBe(false);
  });
});
