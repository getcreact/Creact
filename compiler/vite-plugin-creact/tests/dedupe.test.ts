import {describe, expect, test} from "bun:test";

import {runConfigHooks} from "./support/runtime-build";

const REACT_SPECIFIERS = ["react", "react/jsx-runtime", "react/jsx-dev-runtime", "react-reconciler"];

describe("resolve.dedupe injection", () => {
  test("dedupes every react specifier on a bare config", () => {
    expect(runConfigHooks({}).resolve?.dedupe).toEqual(REACT_SPECIFIERS);
  });

  test("appends to the app's own dedupe list", () => {
    expect(runConfigHooks({resolve: {dedupe: ["lodash"]}}).resolve?.dedupe).toEqual(["lodash", ...REACT_SPECIFIERS]);
  });

  test("does not repeat a specifier the app already listed", () => {
    expect(runConfigHooks({resolve: {dedupe: ["react-reconciler"]}}).resolve?.dedupe).toEqual(["react-reconciler", "react", "react/jsx-runtime", "react/jsx-dev-runtime"]);
  });

  test("leaves other resolve options alone", () => {
    expect(runConfigHooks({resolve: {alias: {"@": "/src"}}}).resolve?.alias).toEqual({"@": "/src"});
  });
});
