import {describe, expect, test} from "bun:test";

import {type CrViewportTest, parseMediaQuery} from "../src/reconciler/style/media-query.js";
import {platformValuesOf} from "../src/reconciler/style/platform-values.js";
import type {CrViewportDims} from "../src/reconciler/style/types.js";

const VIEWPORTS: Record<string, Record<string, unknown>> = {
  "600 wide": {width: 600, height: 0},
  "599 wide": {width: 599, height: 0},
  "601 wide": {width: 601, height: 0},
  "500 wide": {width: 500, height: 0},
  "50 wide": {width: 50, height: 0},
  "950 wide": {width: 950, height: 0},
  "700 wide": {width: 700, height: 0},
  "10 wide": {width: 10, height: 0},
  "480.5 high": {width: 0, height: 480.5},
  "481 high": {width: 0, height: 481},
  dark: {width: 0, height: 0, colorScheme: "dark"},
  "no scheme": {width: 0, height: 0},
  desktop: {width: 1000, height: 600},
  phone: {width: 390, height: 844, pointer: "coarse", deviceScale: 3},
  hybrid: {width: 0, height: 0, pointer: "coarse", anyPointer: ["coarse", "fine"]},
  "pointerless device": {width: 0, height: 0, pointer: "none"},
  "accessibility settings": {width: 0, height: 0, reducedMotion: true, contrast: "more", forcedColors: true, reducedTransparency: true},
  tall: {width: 400, height: 800},
  wide: {width: 1600, height: 900},
  square: {width: 500, height: 500},
};

function matches(query: string, viewport: string): boolean {
  const viewportTest: CrViewportTest | null = parseMediaQuery(query);
  if (!viewportTest) throw new Error(`expected "${query}" to parse`);

  return viewportTest(platformValuesOf(VIEWPORTS[viewport] as unknown as CrViewportDims));
}

function describeMatches(title: string, cases: readonly (readonly [string, string, boolean])[]): void {
  describe(title, () => {
    test.each(cases)("%s on a %s viewport is %p", (query, viewport, expected) => {
      expect(matches(query, viewport)).toBe(expected);
    });
  });
}

describeMatches("width and height bounds are inclusive and and-joined", [
  ["(min-width: 600px)", "600 wide", true],
  ["(min-width: 600px)", "599 wide", false],
  ["(max-width: 600px)", "600 wide", true],
  ["(max-width: 600px)", "601 wide", false],
  ["(max-width: 900px) and (min-width: 100px)", "500 wide", true],
  ["(max-width: 900px) and (min-width: 100px)", "50 wide", false],
  ["(max-width: 900px) and (min-width: 100px)", "950 wide", false],
  ["(max-height: 480.5px) and (min-height: 0px)", "480.5 high", true],
  ["(max-height: 480.5px) and (min-height: 0px)", "481 high", false],
  ["(  MIN-Width :600PX )", "700 wide", true],
]);

describeMatches("the preferred color scheme defaults to light", [
  ["(prefers-color-scheme: dark)", "dark", true],
  ["(prefers-color-scheme: dark)", "no scheme", false],
  ["(min-width: 5px) and (prefers-color-scheme: light)", "10 wide", true],
]);

describeMatches("a desktop browser has a fine pointer, hover and no preferences", [
  ["(hover: hover)", "desktop", true],
  ["(any-hover: hover)", "desktop", true],
  ["(pointer: fine)", "desktop", true],
  ["(any-pointer: fine)", "desktop", true],
  ["(hover)", "desktop", true],
  ["(pointer)", "desktop", true],
  ["(prefers-reduced-motion: no-preference)", "desktop", true],
  ["(prefers-contrast: no-preference)", "desktop", true],
  ["(forced-colors: none)", "desktop", true],
  ["(prefers-reduced-transparency: no-preference)", "desktop", true],
  ["(resolution: 1dppx)", "desktop", true],
  ["(hover: none)", "desktop", false],
  ["(pointer: coarse)", "desktop", false],
  ["(any-pointer: coarse)", "desktop", false],
  ["(prefers-reduced-motion)", "desktop", false],
  ["(prefers-contrast)", "desktop", false],
  ["(forced-colors)", "desktop", false],
]);

describeMatches("a phone has a coarse pointer, no hover and a high resolution", [
  ["(hover: none)", "phone", true],
  ["(pointer: coarse)", "phone", true],
  ["(any-pointer: coarse)", "phone", true],
  ["(any-hover: none)", "phone", true],
  ["(hover)", "phone", false],
  ["(any-pointer: fine)", "phone", false],
  ["(min-resolution: 2dppx)", "phone", true],
  ["(min-resolution: 192dpi)", "phone", true],
  ["(max-resolution: 2x)", "phone", false],
]);

describeMatches("any-pointer reads the device list, none when it is empty", [
  ["(any-pointer: fine)", "hybrid", true],
  ["(any-hover: hover)", "hybrid", true],
  ["(any-pointer: none)", "pointerless device", true],
  ["(any-pointer)", "pointerless device", false],
  ["(pointer: none)", "pointerless device", true],
]);

describeMatches("preferences come from the viewport fields", [
  ["(prefers-reduced-motion: reduce)", "accessibility settings", true],
  ["(prefers-reduced-motion)", "accessibility settings", true],
  ["(prefers-contrast: more)", "accessibility settings", true],
  ["(prefers-contrast: less)", "accessibility settings", false],
  ["(prefers-contrast)", "accessibility settings", true],
  ["(forced-colors: active)", "accessibility settings", true],
  ["(prefers-reduced-transparency: reduce)", "accessibility settings", true],
]);

describeMatches("orientation and aspect-ratio derive from width and height", [
  ["(orientation: portrait)", "tall", true],
  ["(orientation: landscape)", "wide", true],
  ["(orientation: portrait)", "square", true],
  ["(min-aspect-ratio: 16/9)", "wide", true],
  ["(max-aspect-ratio: 16/9)", "wide", true],
  ["(aspect-ratio: 16/9)", "wide", true],
  ["(min-aspect-ratio: 16/9)", "square", false],
  ["(max-aspect-ratio: 1.5)", "square", true],
]);

describeMatches("a not-wrapped atom inverts its feature", [
  ["(not (hover: hover))", "phone", true],
  ["(not (hover))", "phone", true],
  ["(min-width: 300px) and (not (pointer: fine))", "phone", true],
  ["(not (max-aspect-ratio: 1/1))", "phone", false],
]);

describe("unsupported queries", () => {
  test.each([
    "(prefers-color-scheme: sepia)",
    "(min-width: 600px) and (orientation: sideways)",
    "(pointer: thumb)",
    "(not (pointer: thumb))",
    "(grid)",
    "(min-aspect-ratio: 16/0)",
    "(min-width: 40rem)",
    "(constructor: 1px)",
    "",
  ])("%p is rejected", (query) => {
    expect(parseMediaQuery(query)).toBeNull();
  });
});
