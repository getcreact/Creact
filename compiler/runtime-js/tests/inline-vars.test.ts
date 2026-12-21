import {describe, expect, test} from "bun:test";

import {buildPropsForHost} from "../src/reconciler/style/element-style.js";
import {resolveInlineStyleValues} from "../src/reconciler/style/inline-style.js";
import {installStyleGlobalsPerTest, loadStyleTable} from "./support/style-globals.js";

const VARS = {
  "theme-accent": "#3366aa",
  "theme-success": "#44aa88",
  "theme-bg": "#101418",
  "theme-warning": "var(--theme-accent)",
  "theme-ok": "var(--theme-success)",
  "cr-pad": "16px",
  "cr-dim": "0.4",
  größe: "#445566",
  "cr-circular-self": "var(--cr-circular-self)",
  f1: "a",
  f2: "b",
  f3: "c",
  f4: "d",
  f5: "e",
  f6: "f",
};

installStyleGlobalsPerTest({vars: VARS, styles: {}});

describe("resolveInlineStyleValues with var()", () => {
  test("opacity read from a variable reaches the host as a number", () => {
    expect(resolveInlineStyleValues({opacity: "var(--cr-dim)"})).toEqual({opacity: 0.4});
  });

  test("opacity from a calc of plain numbers is a number, not px", () => {
    expect(resolveInlineStyleValues({opacity: "calc(1 / 2)"})).toEqual({opacity: 0.5});
  });

  test("substitutes a single var(--name) reference", () => {
    expect(resolveInlineStyleValues({color: "var(--theme-accent)"})).toEqual({
      color: "#3366aa",
    });
  });

  test("uses fallback when var is not declared", () => {
    expect(resolveInlineStyleValues({color: "var(--cr-unknown, #112233)"})).toEqual({
      color: "#112233",
    });
  });

  test("substitutes a var() with a non-ascii name", () => {
    expect(resolveInlineStyleValues({color: "var(--größe)"})).toEqual({color: "#445566"});
  });

  test("drops unresolved var with no fallback", () => {
    expect(resolveInlineStyleValues({color: "var(--cr-unknown)"})).toEqual({});
  });

  test("resolves nested var() chains (theme-warning -> theme-accent)", () => {
    expect(resolveInlineStyleValues({color: "var(--theme-warning)"})).toEqual({
      color: "#3366aa",
    });
  });

  test("aborts on circular var references (recursion limit)", () => {
    expect(resolveInlineStyleValues({color: "var(--cr-circular-self)"})).toEqual({});
  });

  test("substitutes every var() in a value, however many there are", () => {
    const value = "var(--f1), var(--f2), var(--f3), var(--f4), var(--f5), var(--f6)";
    expect(resolveInlineStyleValues({fontFamily: value})).toEqual({fontFamily: "a, b, c, d, e, f"});
  });

  test("resolves a fallback nested inside a fallback", () => {
    expect(resolveInlineStyleValues({color: "var(--nope, var(--nada, var(--theme-ok)))"})).toEqual({
      color: "#44aa88",
    });
  });

  test("non-string values pass through untouched", () => {
    expect(
      resolveInlineStyleValues({
        opacity: 0.5,
        flexGrow: 1,
        position: "absolute",
      }),
    ).toEqual({opacity: 0.5, flexGrow: 1, position: "absolute"});
  });

  test("var resolving to a px length coerces to a number on numeric props", () => {
    expect(resolveInlineStyleValues({paddingTop: "var(--cr-pad)"})).toEqual({
      paddingTop: 16,
    });
  });

  test("outline width and corner radii coerce to numbers after var substitution", () => {
    const corners = ["borderTopLeftRadius", "borderTopRightRadius", "borderBottomRightRadius", "borderBottomLeftRadius"];
    const style = Object.fromEntries(["outlineWidth", ...corners].map((key) => [key, "var(--cr-pad)"]));

    expect(resolveInlineStyleValues(style)).toEqual(Object.fromEntries(["outlineWidth", ...corners].map((key) => [key, 16])));
  });

  test("buildPropsForHost resolves var() inside inline style", () => {
    expect(buildPropsForHost({style: {color: "var(--theme-accent)"}})).toEqual({color: "#3366aa"});
  });

  test("buildPropsForHost lets a var() inline style win over className", () => {
    loadStyleTable({title: {color: "#000000", fontSize: 28}});

    expect(buildPropsForHost({className: "title", style: {color: "var(--theme-accent)"}})).toEqual({color: "#3366aa", fontSize: 28});
  });
});

describe("resolveInlineStyleValues keeps what the host draws and strips the rest", () => {
  test("linear-gradient values pass through to the host (background)", () => {
    expect(
      resolveInlineStyleValues({
        background: "linear-gradient(180deg, #000, #fff)",
      }),
    ).toEqual({
      background: "linear-gradient(180deg, #000, #fff)",
    });
  });

  test("transform: translate3d(...) is stripped", () => {
    expect(resolveInlineStyleValues({transform: "translate3d(0, 0, 0)"})).toEqual({});
  });

  describe.each(["filter", "backdropFilter"])("%s functions the engine draws are kept, like the compiler keeps them", (prop) => {
    test.each(["blur(4px)", "brightness(1.2) contrast(0.8)", "grayscale(1) invert(0.5) saturate(2) sepia(0.3)", "hue-rotate(90deg)", "Blur(4px) drop-shadow(0 2px 4px #000)"])(
      "%s",
      (value) => {
        expect(resolveInlineStyleValues({[prop]: value})).toEqual({[prop]: value});
      },
    );
  });

  test("a recognizable hex color is preserved", () => {
    expect(resolveInlineStyleValues({color: "#abc123"})).toEqual({
      color: "#abc123",
    });
  });
});
