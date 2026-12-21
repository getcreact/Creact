import {describe, expect, test} from "bun:test";

import parseMediaList from "../src/globals/media-list.js";
import {platformValuesOf} from "../src/reconciler/style/platform-values.js";
import type {CrViewportDims} from "../src/reconciler/style/types.js";

const DESKTOP = {width: 1024, height: 768};

function matchesOnDesktop(query: string, overrides: Record<string, unknown> = {}): boolean {
  return parseMediaList(query).test(platformValuesOf({...DESKTOP, ...overrides} as unknown as CrViewportDims));
}

describe("media list serialisation", () => {
  test.each([
    ["(MIN-WIDTH:600px)", "(min-width: 600px)"],
    ["screen  and (max-width: 10px) ,print", "screen and (max-width: 10px), print"],
    ["", ""],
  ])("%p serialises as %p", (query, media) => {
    expect(parseMediaList(query).media).toBe(media);
  });

  test.each([
    ["(min-width: 600px), (bogus-feature: 1)", "(min-width: 600px), not all"],
    ["only (min-width: 1px)", "not all"],
  ])("an invalid query in %p serialises as not all", (query, media) => {
    expect(parseMediaList(query).media).toBe(media);
  });
});

describe("media types and negation", () => {
  test.each([
    ["all", true],
    ["screen", true],
    ["print", false],
    ["tv", false],
    ["not print", true],
    ["not screen", false],
    ["only screen and (min-width: 600px)", true],
    ["print and (min-width: 600px)", false],
    ["not screen and (max-width: 600px)", true],
    ["not (max-width: 600px)", true],
    ["", true],
  ])("%p matches a desktop screen: %p", (query, expected) => {
    expect(matchesOnDesktop(query)).toBe(expected);
  });
});

describe("media query lists", () => {
  test.each([
    ["print, (min-width: 600px)", true],
    ["print, (max-width: 600px)", false],
    ["(bogus), (min-width: 600px)", true],
  ])("the comma list %p matches when any query does: %p", (query, expected) => {
    expect(matchesOnDesktop(query)).toBe(expected);
  });

  test.each(["(bogus: 1)", "((", "not and (min-width: 1px)"])("the unparseable query %p never matches", (query) => {
    expect(matchesOnDesktop(query)).toBe(false);
  });
});

describe("media features", () => {
  test.each([
    ["(prefers-color-scheme: dark)", {colorScheme: "dark"}, true],
    ["(prefers-color-scheme: dark)", {}, false],
    ["(hover: hover) and (pointer: fine)", {}, true],
    ["(pointer: coarse)", {pointer: "coarse"}, true],
    ["(orientation: landscape)", {}, true],
    ["(prefers-reduced-motion: reduce)", {reducedMotion: true}, true],
    ["(min-resolution: 2dppx)", {deviceScale: 2}, true],
  ])("%p with %o matches: %p", (query, overrides, expected) => {
    expect(matchesOnDesktop(query, overrides)).toBe(expected);
  });

  test.each([
    ["(min-width: 64em)", true],
    ["(min-width: 64.0625rem)", false],
  ])("em and rem lengths use 16px: %p matches %p", (query, expected) => {
    expect(matchesOnDesktop(query)).toBe(expected);
  });

  test.each([
    ["(width >= 1024px)", true],
    ["(width > 1024px)", false],
    ["(width < 1025px)", true],
    ["(width <= 1023px)", false],
    ["(width = 1024px)", true],
    ["(1000px < width)", true],
    ["(1000px <= width < 1024px)", false],
    ["(1000px < width <= 1024px)", true],
    ["(500px < height < 800px)", true],
    ["(width >= 40rem) and (height > 700px)", true],
    ["(1000px < width > 10px)", false],
  ])("the range %p matches like min and max features: %p", (query, expected) => {
    expect(matchesOnDesktop(query)).toBe(expected);
  });
});
