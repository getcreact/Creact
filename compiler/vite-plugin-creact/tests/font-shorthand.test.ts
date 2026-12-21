import {describe, expect, test} from "bun:test";

import {compileCss, compileDeclarations} from "./support/declaration-diagnostics";

const FONT_RESETS = {fontFamily: null, fontSize: null, fontStyle: null, fontWeight: null};

const SYSTEM_FONT = {fontStyle: "normal", fontWeight: 400, fontSize: 13, lineHeight: "normal", fontFamily: "system-ui"};

describe("font shorthand", () => {
  test("expands every part into its longhand", () => {
    expect(compileDeclarations("font: italic bold 12px/30px Georgia, serif")).toEqual({
      style: {fontStyle: "italic", fontWeight: 700, fontSize: 12, lineHeight: "30px", fontFamily: "Georgia, serif"},
      diagnostics: [],
    });
  });

  test("resets the omitted parts to their initial values", () => {
    expect(compileDeclarations("font: 12px sans-serif").style).toEqual({
      fontStyle: "normal",
      fontWeight: 400,
      fontSize: 12,
      lineHeight: "normal",
      fontFamily: "sans-serif",
    });
  });

  test("overrides earlier longhands in the same rule", () => {
    expect(compileDeclarations("font-weight: 700; line-height: 2; font: 12px x").style).toEqual({
      fontStyle: "normal",
      fontWeight: 400,
      fontSize: 12,
      lineHeight: "normal",
      fontFamily: "x",
    });
  });

  test("keeps unitless line-heights and rem sizes like the longhands", () => {
    expect(compileDeclarations("font: 700 1rem/1.5 system-ui").style).toEqual({
      fontStyle: "normal",
      fontWeight: 700,
      fontSize: 16,
      lineHeight: 1.5,
      fontFamily: "system-ui",
    });
  });

  test("resolves an em line-height against its own px size", () => {
    expect(compileDeclarations("font: 12px/1.5em x").style.lineHeight).toBe("18px");
  });

  test("keeps an em line-height a ratio when the size is relative", () => {
    expect(compileDeclarations("font: 2em/1.5em x").style).toEqual({
      fontStyle: "normal",
      fontWeight: 400,
      fontSize: "200%",
      lineHeight: 1.5,
      fontFamily: "x",
    });
  });

  test.each(["bolder", "lighter"])("keeps %s symbolic", (weight) => {
    expect(compileDeclarations(`font: ${weight} 12px x`).style.fontWeight).toBe(weight);
  });

  test("turns oblique with an angle into oblique", () => {
    expect(compileDeclarations("font: oblique 20deg 12px x").style.fontStyle).toBe("oblique");
  });

  test.each([
    ["small-caps bold", 700, "font-variant small-caps"],
    ["condensed", 400, "font-stretch condensed"],
  ])("drops just the %s part it cannot draw", (part, fontWeight, reason) => {
    expect(compileDeclarations(`font: ${part} 12px x`)).toEqual({
      style: {fontStyle: "normal", fontWeight, fontSize: 12, lineHeight: "normal", fontFamily: "x"},
      diagnostics: [`dropped: font: ${reason} [unsupported-value]`],
    });
  });
});

describe("system font keywords", () => {
  test.each(["caption", "icon", "menu", "message-box", "small-caption", "status-bar"])("%s maps to the system UI font", (keyword) => {
    expect(compileDeclarations(`font: ${keyword}`)).toEqual({style: SYSTEM_FONT, diagnostics: []});
  });

  test("a keyword reached through a variable maps too", () => {
    expect(compileCss(":root{--f: caption} .x{font: var(--f)}")).toEqual({style: SYSTEM_FONT, diagnostics: []});
  });
});

describe("css-wide keywords", () => {
  test.each(["inherit", "unset"])("font: %s only resets the UA defaults", (keyword) => {
    expect(compileDeclarations(`font: ${keyword}`)).toEqual({style: FONT_RESETS, diagnostics: []});
  });

  test("font: inherit resets the longhands an earlier rule set", () => {
    expect(compileCss(".x{font: bold 20px x} .x{font: inherit}").style).toEqual(FONT_RESETS);
  });

  test("font: initial is reported like the inherited longhands", () => {
    expect(compileDeclarations("font: initial")).toEqual({
      style: FONT_RESETS,
      diagnostics: ["dropped: font: initial (an inherited property cannot be reset to its initial value) [unsupported-value]"],
    });
  });
});
