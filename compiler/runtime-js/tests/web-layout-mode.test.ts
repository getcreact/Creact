import {afterEach, describe, expect, test} from "bun:test";

import {translateProps} from "../src/web/css/translate.js";
import {resolveSettings} from "../src/web/host/settings.js";
import {type CrLayoutMode, configuredModules, layoutModeOf} from "../src/web/modules.js";
import type {CrDomWindow} from "../src/web/types.js";

const win = {innerWidth: 800, innerHeight: 600} as CrDomWindow;

const globals = globalThis as {__CREACT_MODULES__?: unknown};

function flexCss(value: unknown, layout: "browser" | "native"): string | undefined {
  return translateProps("box", {flex: value}, "/", layout).css.flex;
}

afterEach(() => {
  delete globals.__CREACT_MODULES__;
});

describe("flex in each layout mode", () => {
  test("browser layout writes flex as given", () => {
    expect(flexCss(1, "browser")).toBe("1");
  });

  test.each([
    [1, "1 0 0px"],
    ["2", "2 0 0px"],
    [0, "0 0 auto"],
    ["1 1 auto", "1 1 auto"],
  ])("native layout writes flex: %p as %p, like the native host", (value, css) => {
    expect(flexCss(value, "native")).toBe(css);
  });

  test("an explicit flexShrink is written after the native flex shorthand", () => {
    const css = translateProps("box", {flexShrink: 1, flex: 1}, "/", "native").css;
    const keys = Object.keys(css);

    expect(css.flex).toBe("1 0 0px");
    expect(css["flex-shrink"]).toBe("1");
    expect(keys.indexOf("flex")).toBeLessThan(keys.indexOf("flex-shrink"));
  });
});

describe("layout mode selection", () => {
  test.each<[readonly string[], CrLayoutMode]>([
    [["browser-layout"], "browser"],
    [[], "native"],
    [["svg-raster"], "native"],
  ])("the module list %p picks %p layout", (modules, mode) => {
    expect(layoutModeOf(modules)).toBe(mode);
  });

  test("without a plugin define the host uses browser layout", () => {
    expect(configuredModules()).toEqual(["browser-layout"]);
    expect(resolveSettings({}, win).layoutMode).toBe("browser");
  });

  test("the plugin define picks the modules", () => {
    globals.__CREACT_MODULES__ = [];

    expect(configuredModules()).toEqual([]);
    expect(resolveSettings({}, win).layoutMode).toBe("native");
  });

  test("a single module name in the plugin define is a one-module list", () => {
    globals.__CREACT_MODULES__ = "browser-layout";

    expect(configuredModules()).toEqual(["browser-layout"]);
  });

  test("the modules option wins over the plugin define", () => {
    globals.__CREACT_MODULES__ = [];

    expect(resolveSettings({modules: ["browser-layout"]}, win).layoutMode).toBe("browser");
  });
});
