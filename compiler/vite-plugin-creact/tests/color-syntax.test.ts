import {describe, expect, test} from "bun:test";

import {lcssColorToHex} from "../src/values/color";
import {styleOf} from "./support/extract";

function colorStyle(value: string): Record<string, unknown> {
  return styleOf(`.a { color: ${value} }`, "a");
}

const COLOR_PROPERTIES: readonly (readonly [string, string])[] = [
  ["color", "color"],
  ["background-color", "backgroundColor"],
  ["border-color", "borderColor"],
  ["border-top-color", "borderTopColor"],
  ["border-right-color", "borderRightColor"],
  ["border-bottom-color", "borderBottomColor"],
  ["border-left-color", "borderLeftColor"],
  ["outline-color", "outlineColor"],
  ["text-decoration-color", "textDecorationColor"],
];

const SYNTAXES: readonly (readonly [string, string])[] = [
  ["#123456", "#123456"],
  ["#abc", "#aabbcc"],
  ["#abcd", "#aabbccdd"],
  ["#12345678", "#12345678"],
  ["rgb(1, 2, 3)", "#010203"],
  ["rgb(1 2 3)", "#010203"],
  ["rgba(1, 2, 3, 0.4)", "#01020366"],
  ["rgb(1 2 3 / 40%)", "#01020366"],
  ["rgb(50% 20% 10%)", "#80331a"],
  ["hsl(10, 20%, 30%)", "#5c423d"],
  ["hsl(10 20% 30%)", "#5c423d"],
  ["hsla(10, 20%, 30%, 0.5)", "#5c423d80"],
  ["hwb(90 10% 20%)", "#73cc1a"],
  ["hwb(90 10% 20% / 50%)", "#73cc1a80"],
  ["lab(50% 40 59.5)", "#bf5700"],
  ["lch(52.2% 72.2 50)", "#cd561a"],
  ["oklab(0.4 0.1 0.05)", "#792925"],
  ["oklch(0.7 0.1 200)", "#40b1b7"],
  ["rebeccapurple", "#663399"],
  ["red", "#ff0000"],
  ["transparent", "#00000000"],
  ["currentColor", "currentColor"],
  ["color(srgb 0.1 0.2 0.3)", "#1a334d"],
  ["color(display-p3 1 0.5 0)", "#ff7600"],
  ["color-mix(in srgb, red 50%, blue)", "#800080"],
];

describe("every color syntax on every color property", () => {
  for (const [property, key] of COLOR_PROPERTIES) {
    describe(property, () => {
      test.each(SYNTAXES)(`%s emits ${key}: %s`, (css, expected) => {
        expect(styleOf(`.a { ${property}: ${css} }`, "a")).toEqual({[key]: expected});
      });
    });
  }
});

const WIDE_GAMUT_ANCHORS: readonly (readonly [string, string])[] = [
  ["lab(100% 0 0)", "#ffffff"],
  ["lab(0% 0 0)", "#000000"],
  ["oklab(1 0 0)", "#ffffff"],
  ["oklab(0 0 0)", "#000000"],
  ["lch(100% 0 0)", "#ffffff"],
  ["lab(54.29 80.81 69.89)", "#ff0000"],
  ["lch(54.29 106.84 40.85)", "#ff0000"],
  ["oklch(0.62796 0.25768 29.234)", "#ff0000"],
  ["oklch(0.86644 0.29483 142.495)", "#00ff00"],
  ["oklch(0.45201 0.31321 264.052)", "#0000ff"],
  ["color(srgb 1 1 1)", "#ffffff"],
  ["color(srgb 0 0 0)", "#000000"],
  ["color(srgb-linear 1 1 1)", "#ffffff"],
  ["color(display-p3 0 0 0)", "#000000"],
  ["color(display-p3 1 1 1)", "#ffffff"],
  ["color(a98-rgb 1 1 1)", "#ffffff"],
  ["color(prophoto-rgb 1 1 1)", "#ffffff"],
  ["color(rec2020 1 1 1)", "#ffffff"],
  ["color(xyz 0.9504559 1 1.0890578)", "#ffffff"],
  ["color(xyz-d50 0.9642957 1 0.8251046)", "#ffffff"],
];

describe("wide-gamut colors convert to sRGB", () => {
  test.each(WIDE_GAMUT_ANCHORS)("%s is %s", (css, expected) => {
    expect(colorStyle(css)).toEqual({color: expected});
  });

  test.each([
    ["lab(50% 40 59.5 / 0.5)", "#bf570080"],
    ["oklch(0.7 0.1 200 / 50%)", "#40b1b780"],
    ["color(display-p3 1 0.5 0 / 50%)", "#ff760080"],
  ])("the alpha of %s survives the conversion", (css, expected) => {
    expect(colorStyle(css)).toEqual({color: expected});
  });

  test.each([
    ["color(display-p3 1 0 0)", "#ff0000"],
    ["oklch(0.9 0.4 140)", "#00ff00"],
  ])("out-of-gamut %s clamps into sRGB", (css, expected) => {
    expect(colorStyle(css)).toEqual({color: expected});
  });
});

describe("colors with none components", () => {
  test.each([
    ["hsl(none 0% 50%)", "#808080"],
    ["hwb(none 20% 20%)", "#cc3333"],
    ["rgb(none 128 255)", "#0080ff"],
    ["lab(50 none none)", "#777777"],
  ])("none channels in %s count as zero", (css, expected) => {
    expect(colorStyle(css)).toEqual({color: expected});
  });
});

describe("border-color shorthand keeps per-side colors", () => {
  function borderColorStyle(value: string): Record<string, unknown> {
    return styleOf(`.a { border-color: ${value} }`, "a");
  }

  test("four wide-gamut colors each resolve", () => {
    expect(borderColorStyle("lab(50% 40 59.5) oklch(0.7 0.1 200) red #abc")).toEqual({
      borderTopColor: "#bf5700",
      borderRightColor: "#40b1b7",
      borderBottomColor: "#ff0000",
      borderLeftColor: "#aabbcc",
    });
  });

  test("a uniform wide-gamut color collapses to one key", () => {
    expect(borderColorStyle("oklch(0.7 0.1 200)")).toEqual({borderColor: "#40b1b7"});
  });
});

describe("hwb() mixes in whiteness and blackness", () => {
  function hwb(h: number, w: number, b: number, alpha = 1): string | null {
    return lcssColorToHex({type: "hwb", h, w, b, alpha});
  }

  test("whiteness and blackness both move the channel", () => {
    expect(hwb(90, 20, 30)).toBe("#73b333");
    expect(hwb(0, 50, 0)).toBe("#ff8080");
  });

  test("no whiteness or blackness leaves the pure hue", () => {
    expect(hwb(0, 0, 0)).toBe("#ff0000");
  });

  test("w + b >= 1 collapses to grey at w / (w + b)", () => {
    expect(hwb(0, 25, 75)).toBe("#404040");
    expect(hwb(200, 60, 50)).toBe("#8b8b8b");
  });

  test("an alpha argument adds the alpha byte", () => {
    expect(hwb(120, 10, 10, 0.5)).toBe("#1ae61a80");
  });

  test.each([
    ["hwb(90 20% 30%)", "#73b333"],
    ["hwb(0 50% 0%)", "#ff8080"],
    ["hwb(200 60% 50% / 0.5)", "#8b8b8b80"],
  ])("a literal %s in CSS emits the same hex as hwb()", (css, expected) => {
    expect(colorStyle(css)).toEqual({color: expected});
  });
});
