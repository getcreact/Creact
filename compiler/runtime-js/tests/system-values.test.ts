import {afterEach, describe, expect, test} from "bun:test";
import {readFileSync} from "node:fs";
import {join} from "node:path";
import {noteViewportChanged} from "../src/reconciler/style/viewport.js";
import {systemVarValue} from "../src/reconciler/style/system-values.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";

const paintEffectsHeader = readFileSync(join(import.meta.dir, "../../../runtime/src/render/style/paint_effects.h"), "utf8");

function nativeAccent(name: string): string {
  const rgba = new RegExp(`constexpr uint32_t ${name} = 0x([0-9A-Fa-f]{6})FFu;`).exec(paintEffectsHeader)?.[1];
  if (rgba === undefined) throw new Error(`${name} not found in paint_effects.h`);

  return `#${rgba.toLowerCase()}`;
}

function setViewport(extra: Record<string, unknown>): void {
  hostGlobals.__cr_viewport = {width: 800, height: 600, ...extra};
  noteViewportChanged();
}

afterEach(() => {
  clearHostGlobals("__cr_viewport");
  noteViewportChanged();
});

const HOST_SYSTEM_COLORS = {
  canvas: "#101010ff",
  canvasText: "#eeeeeeff",
  highlight: "#ff8800ff",
  highlightText: "#000000ff",
  linkText: "#00ffffff",
  grayText: "#777777ff",
  buttonFace: "#202020ff",
  buttonText: "#fafafaff",
};

function valueOn(extra: Record<string, unknown>, name: string): string | undefined {
  setViewport(extra);

  return systemVarValue(name);
}

describe("accent colors", () => {
  test("the accent comes from the host", () => {
    expect(valueOn({accent: "#ff0000ff"}, "creact-sys-accentcolor")).toBe("#ff0000ff");
  });

  test.each([
    ["light", {}, "#0078d4", "kDefaultAccentRgba"],
    ["dark", {colorScheme: "dark"}, "#4cc2ff", "kDefaultDarkAccentRgba"],
  ])("without a host accent the %s scheme uses the native default accent", (_scheme, extra, expected, nativeName) => {
    expect(valueOn(extra, "creact-sys-accentcolor")).toBe(expected);
    expect(expected).toBe(nativeAccent(nativeName));
  });

  test("the accent text comes from the host when given", () => {
    expect(valueOn({accent: "#ffff00ff", accentText: "#123456ff"}, "creact-sys-accentcolortext")).toBe("#123456ff");
  });

  test.each([
    ["#ffff00ff", "#000000"],
    ["#000080ff", "#ffffff"],
    ["#ffffff", "#000000"],
    ["rgb(1, 2, 3)", "#ffffff"],
  ])("without host accent text the accent %s gets the contrasting text %s", (accent, expected) => {
    expect(valueOn({accent}, "creact-sys-accentcolortext")).toBe(expected);
  });
});

describe("system colors", () => {
  test.each([
    ["creact-sys-canvas", "#101010ff"],
    ["creact-sys-canvastext", "#eeeeeeff"],
    ["creact-sys-highlight", "#ff8800ff"],
    ["creact-sys-highlighttext", "#000000ff"],
    ["creact-sys-linktext", "#00ffffff"],
    ["creact-sys-graytext", "#777777ff"],
    ["creact-sys-buttonface", "#202020ff"],
    ["creact-sys-buttontext", "#fafafaff"],
  ])("%s comes from the host when given", (name, expected) => {
    expect(valueOn({systemColors: HOST_SYSTEM_COLORS}, name)).toBe(expected);
  });

  test.each([
    ["light", {}, "creact-sys-canvas", "#ffffff"],
    ["light", {}, "creact-sys-canvastext", "#000000"],
    ["dark", {colorScheme: "dark", systemColors: {canvas: ""}}, "creact-sys-canvas", "#121212"],
    ["dark", {colorScheme: "dark", systemColors: {canvas: ""}}, "creact-sys-buttontext", "#ffffff"],
  ])("without host colors the %s scheme defaults %s to %s", (_scheme, extra, name, expected) => {
    expect(valueOn(extra, name)).toBe(expected);
  });

  test.each([
    ["creact-sys-highlight", "#ffff00ff"],
    ["creact-sys-highlighttext", "#000000"],
  ])("without a host highlight %s follows the accent", (name, expected) => {
    expect(valueOn({accent: "#ffff00ff"}, name)).toBe(expected);
  });
});

describe("environment insets", () => {
  test.each([
    ["top", "12.5px"],
    ["left", "3px"],
    ["right", "0px"],
    ["bottom", "0px"],
  ])("the safe area inset %s is %s, zero by default", (side, expected) => {
    expect(valueOn({safeArea: {top: 12.5, left: 3}}, `creact-env-safe-area-inset-${side}`)).toBe(expected);
  });

  test.each([
    ["top", "350px"],
    ["left", "0px"],
    ["width", "800px"],
    ["height", "250px"],
  ])("the keyboard inset %s describes the soft keyboard along the bottom edge as %s", (part, expected) => {
    expect(valueOn({softKeyboardInset: 250}, `creact-env-keyboard-inset-${part}`)).toBe(expected);
  });

  test.each(["top", "width", "height"])("without a soft keyboard the keyboard inset %s is zero", (part) => {
    expect(valueOn({softKeyboardInset: -5}, `creact-env-keyboard-inset-${part}`)).toBe("0px");
  });
});

test("an unknown system name has no value", () => {
  expect(valueOn({}, "creact-sys-nope")).toBeUndefined();
});
