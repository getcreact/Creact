import {describe, expect, test} from "bun:test";

import {resolveOptions} from "../src/options";
import type {CrPluginOptions} from "../src/types";

function rejects(options: CrPluginOptions, pattern: RegExp): void {
  expect(() => resolveOptions(options)).toThrow(pattern);
}

describe("resolveOptions", () => {
  test("defaults the runtime entry to creact", () => {
    expect(resolveOptions(undefined).runtimeJsEntry).toBe("@getcreact/creact");
  });

  test("defaults the variant pseudos to hover, active and focus", () => {
    expect(resolveOptions(undefined).variantPseudos).toEqual(["hover", "active", "focus"]);
  });

  test("defaults the runtime var prefix to --cr-runtime-", () => {
    expect(resolveOptions(undefined).runtimeVarPrefix).toBe("--cr-runtime-");
  });

  test("defaults browserLayout to true", () => {
    expect(resolveOptions(undefined).browserLayout).toBe(true);
  });

  test("turns browserLayout off", () => {
    expect(resolveOptions({browserLayout: false}).browserLayout).toBe(false);
  });

  test("accepts an empty runtimeVarPrefix to disable runtime variables", () => {
    expect(resolveOptions({runtimeVarPrefix: ""}).runtimeVarPrefix).toBe("");
  });

  test.each([[{include: ["dom"]}], [{exclude: ["mediaqueries"]}]] as const)("keeps the features list %p", (features) => {
    expect(resolveOptions({features}).features).toEqual(features);
  });

  test("keeps a known globals list", () => {
    expect(resolveOptions({globals: {include: ["url"]}}).globals).toEqual({include: ["url"]});
  });

  test("rejects an unknown variant pseudo", () => {
    rejects({variantPseudos: ["hover", "visited" as "hover"]}, /variantPseudos.*visited/);
  });

  test("rejects an unknown target", () => {
    rejects({target: "es5" as "es2020"}, /target/);
  });

  test.each([
    [{rootFontSizePx: 0}, /rootFontSizePx/],
    [{viewportWidth: -1}, /viewportWidth/],
    [{viewportHeight: Number.NaN}, /viewportHeight/],
  ])("rejects the non-positive size %p", (options, pattern) => {
    rejects(options, pattern);
  });

  test("rejects a browserLayout that is not a boolean", () => {
    rejects({browserLayout: "native" as unknown as boolean}, /browserLayout.*native/);
  });

  test("rejects a runtimeVarPrefix that is not a custom property prefix", () => {
    rejects({runtimeVarPrefix: "cr-runtime-"}, /runtimeVarPrefix/);
  });

  test("rejects an unknown feature to include", () => {
    rejects({features: {include: ["dialogs" as "dialog"]}}, /features.*dialogs/);
  });

  test("rejects an unknown feature to exclude", () => {
    rejects({features: {exclude: ["events" as "handlers"]}}, /features.*events/);
  });

  test("rejects an unknown global to include", () => {
    rejects({globals: {include: ["urls" as "url"]}}, /globals.*urls/);
  });

  test("rejects an unknown global to exclude", () => {
    rejects({globals: {exclude: ["Blob" as "blob"]}}, /globals.*Blob/);
  });

  test("rejects an unknown option name", () => {
    rejects({viewportWidht: 800} as CrPluginOptions, /viewportWidht/);
  });

  test("rejects a diagnostics level that is not a level string", () => {
    rejects({diagnostics: {level: {level: "warn"} as unknown as "warn"}}, /diagnostics\.level/);
  });
});
