import {afterEach, describe, expect, test} from "bun:test";
import {platformValues, platformValuesOf} from "../src/reconciler/style/platform-values.js";
import {getViewport, noteViewportChanged} from "../src/reconciler/style/viewport.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";

afterEach(() => {
  clearHostGlobals("__cr_viewport");
  noteViewportChanged();
});

describe("platformValuesOf", () => {
  test("defaults from width and height only", () => {
    expect(platformValuesOf({width: 800, height: 600})).toEqual({
      width: 800,
      height: 600,
      colorScheme: "light",
      pointer: "fine",
      hover: "hover",
      anyPointer: ["fine"],
      anyHover: "hover",
      contrast: "no-preference",
      forcedColors: false,
      reducedMotion: false,
      reducedTransparency: false,
      deviceScale: 1,
      safeArea: {top: 0, right: 0, bottom: 0, left: 0},
      softKeyboardInset: 0,
      accent: null,
      accentText: null,
      systemColors: {canvas: null, canvasText: null, highlight: null, highlightText: null, linkText: null, grayText: null, buttonFace: null, buttonText: null},
    });
  });

  test("a coarse pointer defaults to a touch device without hover", () => {
    expect(platformValuesOf({width: 1, height: 1, pointer: "coarse"})).toMatchObject({hover: "none", anyPointer: ["coarse"], anyHover: "none"});
  });

  test("no pointer gives an empty anyPointer", () => {
    expect(platformValuesOf({width: 1, height: 1, pointer: "none"}).anyPointer).toEqual([]);
  });

  test("unknown words fall back to the defaults", () => {
    expect(platformValuesOf({width: 1, height: 1, pointer: "pen", hover: "maybe", contrast: "loud"})).toMatchObject({
      pointer: "fine",
      hover: "hover",
      contrast: "no-preference",
    });
  });

  test("anyPointer keeps the known devices only", () => {
    expect(platformValuesOf({width: 1, height: 1, anyPointer: ["coarse", "fine", "bogus"]}).anyPointer).toEqual(["coarse", "fine"]);
  });

  test("anyHover follows a fine pointer in anyPointer while hover follows the primary pointer", () => {
    expect(platformValuesOf({width: 1, height: 1, pointer: "coarse", anyPointer: ["fine"]})).toMatchObject({hover: "none", anyHover: "hover"});
  });

  test("a partial safe area fills the rest with zero", () => {
    expect(platformValuesOf({width: 1, height: 1, safeArea: {top: 20}}).safeArea).toEqual({top: 20, right: 0, bottom: 0, left: 0});
  });

  test("a non-object safe area is ignored", () => {
    expect(platformValuesOf({width: 1, height: 1, safeArea: 5}).safeArea).toEqual({top: 0, right: 0, bottom: 0, left: 0});
  });

  test.each([
    [2, 2],
    [Number.NaN, 1],
  ])("the device scale %p becomes %p", (deviceScale, expected) => {
    expect(platformValuesOf({width: 1, height: 1, deviceScale}).deviceScale).toBe(expected);
  });

  test.each([
    [240, 240],
    [-3, 0],
    [Number.NaN, 0],
  ])("the soft keyboard inset %p becomes %p", (softKeyboardInset, expected) => {
    expect(platformValuesOf({width: 1, height: 1, softKeyboardInset}).softKeyboardInset).toBe(expected);
  });

  test("system colors keep the given colors only", () => {
    expect(platformValuesOf({width: 1, height: 1, systemColors: {canvas: "#000000ff", highlight: "", linkText: 7}}).systemColors).toMatchObject({
      canvas: "#000000ff",
      highlight: null,
      linkText: null,
    });
  });

  test("non-object system colors give none", () => {
    expect(platformValuesOf({width: 1, height: 1, systemColors: "red"}).systemColors.canvas).toBeNull();
  });

  test("an empty accent is no accent, the accent text stays", () => {
    expect(platformValuesOf({width: 1, height: 1, accent: "", accentText: "#ffffffff"})).toMatchObject({accent: null, accentText: "#ffffffff"});
  });
});

describe("platformValues", () => {
  test("returns the same record for the same viewport object", () => {
    hostGlobals.__cr_viewport = {width: 800, height: 600};
    expect(platformValues()).toBe(platformValues());
  });

  test("rebuilds after a viewport change", () => {
    hostGlobals.__cr_viewport = {width: 800, height: 600};
    const first = platformValues();

    noteViewportChanged();

    expect(platformValues()).not.toBe(first);
  });

  test("rebuilds for a new viewport object", () => {
    hostGlobals.__cr_viewport = {width: 800, height: 600};
    const first = platformValues();

    hostGlobals.__cr_viewport = {width: 1024, height: 600};

    expect(platformValues()).not.toBe(first);
    expect(platformValues().width).toBe(1024);
  });

  test("rebuilds when the same viewport object changes size", () => {
    const viewport = {width: 800, height: 600};
    hostGlobals.__cr_viewport = viewport;
    const first = platformValues();

    viewport.width = 1024;

    expect(platformValues()).not.toBe(first);
    expect(platformValues().width).toBe(1024);
  });

  test("rebuilds when the same viewport object changes color scheme", () => {
    const viewport: {width: number; height: number; colorScheme?: "light" | "dark"} = {width: 800, height: 600};
    hostGlobals.__cr_viewport = viewport;
    const first = platformValues();

    viewport.colorScheme = "dark";

    expect(platformValues()).not.toBe(first);
    expect(platformValues().colorScheme).toBe("dark");
  });

  test("keeps one viewport while the host has set none", () => {
    expect(getViewport()).toBe(getViewport());
  });

  test("keeps one record while the host has set no viewport", () => {
    expect(platformValues()).toBe(platformValues());
  });
});
