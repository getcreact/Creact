import {describe, expect, test} from "bun:test";

import {resolveStyle} from "../src/reconciler/style/element-style.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {installStyleGlobalsPerTest} from "./support/style-globals.js";

installStyleGlobalsPerTest({
  styles: {
    "btn-primary": {backgroundColor: "#3b82f6", paddingY: 12, paddingX: 20},
    "btn-primary:hover": {backgroundColor: "#2563eb"},
    "btn-primary:active": {backgroundColor: "#1d4ed8"},
    outline: {borderColor: "#64748b", borderWidth: 1},
    title: {color: "#f8fafc", fontSize: 28},
  },
});

describe("resolveStyle", () => {
  test.each([
    ["a missing className", undefined],
    ["an empty string", ""],
    ["an empty array", []],
  ])("resolves %s to an empty style", (_name, className) => {
    expect(resolveStyle(className)).toEqual({});
  });

  test("a cold array entry holding several names resolves like the joined string", () => {
    const fromArray = resolveStyle(["btn-primary outline"]);
    invalidateStyleCache();

    expect(fromArray).toEqual(resolveStyle("btn-primary outline"));
  });

  test("a warm array entry holding several names resolves like the cached joined string", () => {
    const fromString = resolveStyle("btn-primary outline");

    expect(resolveStyle(["btn-primary outline"])).toEqual(fromString);
  });

  test("looks up a single class", () => {
    expect(resolveStyle("title")).toEqual({color: "#f8fafc", fontSize: 28});
  });

  test("merges the props of several classes", () => {
    expect(resolveStyle("btn-primary outline")).toEqual({
      backgroundColor: "#3b82f6",
      paddingY: 12,
      paddingX: 20,
      borderColor: "#64748b",
      borderWidth: 1,
    });
  });

  test("accepts an array of class names", () => {
    expect(resolveStyle(["title", "outline"])).toEqual({color: "#f8fafc", fontSize: 28, borderColor: "#64748b", borderWidth: 1});
  });

  test("lays the :hover variant over the base", () => {
    expect(resolveStyle("btn-primary", "hover")).toEqual({backgroundColor: "#2563eb", paddingY: 12, paddingX: 20});
  });

  test("applies the :active variant", () => {
    expect(resolveStyle("btn-primary", "active").backgroundColor).toBe("#1d4ed8");
  });

  test("accepts a state object", () => {
    expect(resolveStyle("btn-primary", {hover: true}).backgroundColor).toBe("#2563eb");
  });

  test(":active wins over :hover when both are on", () => {
    expect(resolveStyle("btn-primary", {hover: true, active: true}).backgroundColor).toBe("#1d4ed8");
  });

  test("several classes under hover merge each base with its hover variant", () => {
    expect(resolveStyle("btn-primary outline", {hover: true})).toEqual({
      backgroundColor: "#2563eb",
      paddingY: 12,
      paddingX: 20,
      borderColor: "#64748b",
      borderWidth: 1,
    });
  });

  test("an unknown class resolves to nothing", () => {
    expect(resolveStyle("does-not-exist")).toEqual({});
  });

  test("an unknown class is skipped next to a known one", () => {
    expect(resolveStyle("title does-not-exist")).toEqual({color: "#f8fafc", fontSize: 28});
  });
});
