import {describe, expect, test} from "bun:test";

import {declarationsStyle, extract, stylesOf} from "./support/extract";

describe("rem", () => {
  test("converts to px against the default root font size", () => {
    expect(declarationsStyle("padding: 1rem; font-size: 0.875rem")).toEqual({paddingY: 16, paddingX: 16, fontSize: 14});
  });

  test("honours a custom rootFontSizePx", () => {
    expect(stylesOf(".x { padding: 1rem; }", {rootFontSizePx: 20}).x).toEqual({paddingY: 20, paddingX: 20});
  });

  test("converts a border radius to px", () => {
    expect(declarationsStyle("border-radius: 1rem")).toEqual({borderRadius: 16});
  });
});

describe("em", () => {
  test.each([
    [12, 0.6],
    [16, 0.8],
    [24, 1.2],
    [32, 1.6],
  ])("resolves against a %ipx font-size declared in the same rule", (size, expected) => {
    expect(declarationsStyle(`font-size: ${size}px; letter-spacing: 0.05em`)).toEqual({fontSize: size, letterSpacing: expected});
  });

  test("falls back to the root font size when the rule sets no font-size", () => {
    expect(declarationsStyle("letter-spacing: 0.05em")).toEqual({letterSpacing: 0.8});
  });

  test("honours a custom rootFontSizePx as its fallback base", () => {
    expect(stylesOf(".x { letter-spacing: 0.5em; }", {rootFontSizePx: 20}).x).toEqual({letterSpacing: 10});
  });

  test("declaration order does not change the base", () => {
    expect(declarationsStyle("font-size: 32px; padding-top: 0.5em").paddingTop).toBe(16);
    expect(declarationsStyle("padding-top: 0.5em; font-size: 32px").paddingTop).toBe(16);
  });

  test("the last font-size in a rule wins as the base", () => {
    expect(declarationsStyle("font-size: 10px; font-size: 40px; width: 1em")).toEqual({fontSize: 40, width: 40});
  });

  test("a rem font-size still sets the base for the rest of the rule", () => {
    expect(declarationsStyle("font-size: 2rem; letter-spacing: 0.25em")).toEqual({fontSize: 32, letterSpacing: 8});
  });

  test("an unresolvable font-size leaves the base at the root size", () => {
    expect(declarationsStyle("font-size: 150%; letter-spacing: 0.5em")).toEqual({fontSize: "150%", letterSpacing: 8});
  });

  test("a shadow uses the rule font-size too", () => {
    expect(declarationsStyle("font-size: 24px; text-shadow: 0 0 0.5em #000").textShadow).toBe("0px 0px 12px #000000");
  });

  test("the base is per rule, not shared between rules", () => {
    const styles = stylesOf(".big { font-size: 32px; letter-spacing: 0.5em; } .plain { letter-spacing: 0.5em; }");

    expect(styles.big?.letterSpacing).toBe(16);
    expect(styles.plain?.letterSpacing).toBe(8);
  });
});

describe("font-size relative to the parent", () => {
  test("an em font-size is a parent percentage while other em lengths assume a root-sized parent", () => {
    expect(declarationsStyle("font-size: 0.875em; letter-spacing: 0.4em")).toEqual({fontSize: "87.5%", letterSpacing: 5.6});
  });

  test("a percentage font-size is kept", () => {
    expect(declarationsStyle("font-size: 150%")).toEqual({fontSize: "150%"});
  });

  test("a font-size mixing em and px keeps the parent-relative part", () => {
    expect(declarationsStyle("font-size: calc(1em + 2px)")).toEqual({fontSize: "calc(100% + 2px)"});
    expect(declarationsStyle("font-size: calc(2rem - 1em)")).toEqual({fontSize: "calc(-100% + 32px)"});
  });
});

describe("pt", () => {
  test("converts to px at 96 / 72", () => {
    expect(declarationsStyle("font-size: 12pt")).toEqual({fontSize: 16});
  });
});

describe("viewport units", () => {
  test("stay live on layout lengths", () => {
    expect(declarationsStyle("height: 50vh")).toEqual({height: "50vh"});
    expect(declarationsStyle("width: 25vw")).toEqual({width: "25vw"});
  });

  test("are baked against the default build viewport on other properties", () => {
    const result = extract(".x{border-top-left-radius:1vw}");

    expect(result.styles.x).toEqual({borderTopLeftRadius: 12.8});
    expect(result.warnings).toEqual([]);
  });

  test("are baked against a custom build viewport on other properties", () => {
    const styles = stylesOf(".x { height: 100vh; border-top-left-radius: 1vw; letter-spacing: 1vh; }", {viewportHeight: 1080, viewportWidth: 1920});

    expect(styles.x).toEqual({height: "100vh", borderTopLeftRadius: 19.2, letterSpacing: 10.8});
  });

  test("inside calc() on a non-layout property are baked", () => {
    expect(declarationsStyle("letter-spacing: calc(1vw + 1px)")).toEqual({letterSpacing: 13.8});
  });

  test("inside clamp() on a non-layout property are baked before clamping", () => {
    expect(declarationsStyle("font-size: clamp(56px, 8vw, 130px)")).toEqual({fontSize: 102.4});
  });
});
