import {describe, expect, test} from "bun:test";

import {declarationsStyle, declarationsSummary, styleOf} from "./support/extract";

const ONE_DROPPED = "dropped 1 unsupported features (1 unsupported values)";

describe("font-weight", () => {
  test.each([
    ["bold", 700],
    ["normal", 400],
    ["100", 100],
    ["600", 600],
    ["900", 900],
  ])("%s is weight %i", (value, weight) => {
    expect(declarationsStyle(`font-weight: ${value};`)).toEqual({fontWeight: weight});
  });

  test("a weight below the CSS range is clamped to 1", () => {
    expect(declarationsStyle("font-weight: 0;")).toEqual({fontWeight: 1});
  });

  test.each(["bolder", "lighter"])("the relative %s keyword is kept for the runtime to resolve", (relative) => {
    expect(declarationsStyle(`font-weight: ${relative};`)).toEqual({fontWeight: relative});
    expect(declarationsSummary(`font-weight: ${relative};`)).toBeNull();
  });
});

describe("line-height", () => {
  test("a unitless ratio stays a number", () => {
    expect(declarationsStyle("line-height: 1.5;")).toEqual({lineHeight: 1.5});
  });

  test("a px length stays a string so it is not read as a ratio", () => {
    expect(declarationsStyle("line-height: 24px;")).toEqual({lineHeight: "24px"});
  });

  test("a rem length resolves to px", () => {
    expect(declarationsStyle("line-height: 1.5rem;")).toEqual({lineHeight: "24px"});
  });

  test("em resolves against the rule's own font-size when the rule sets one", () => {
    expect(declarationsStyle("font-size: 12px; line-height: 1.5em;")).toEqual({fontSize: 12, lineHeight: "18px"});
  });

  test("em without a font-size in the rule becomes a ratio of the element's font-size", () => {
    expect(declarationsStyle("line-height: 1.5em;")).toEqual({lineHeight: 1.5});
  });

  test.each([
    ["150%", 1.5],
    ["100%", 1],
  ])("a percentage of %s becomes the ratio %d", (value, ratio) => {
    expect(declarationsStyle(`line-height: ${value};`)).toEqual({lineHeight: ratio});
  });

  test("the normal keyword is emitted instead of dropped", () => {
    expect(declarationsStyle("line-height: normal;")).toEqual({lineHeight: "normal"});
  });
});

describe("text-transform", () => {
  test.each(["uppercase", "lowercase", "capitalize"])("the %s casing keyword passes through", (casing) => {
    expect(declarationsStyle(`text-transform: ${casing};`)).toEqual({textTransform: casing});
  });

  test("a width transform it cannot carry falls back to none and is counted", () => {
    expect(declarationsStyle("text-transform: full-width;")).toEqual({textTransform: "none"});
    expect(declarationsSummary("text-transform: full-width;")).toBe(ONE_DROPPED);
  });
});

describe("font shorthand", () => {
  test("em lengths in the rule resolve against the shorthand's size", () => {
    expect(declarationsStyle("font: 20px/1 x; padding: 1em;")).toEqual({
      fontStyle: "normal",
      fontWeight: 400,
      fontSize: 20,
      lineHeight: 1,
      fontFamily: "x",
      paddingY: 20,
      paddingX: 20,
    });
  });

  test("a later font-size wins over the shorthand's size for em lengths", () => {
    expect(declarationsStyle("font: 20px x; font-size: 10px; margin: 1em;")).toEqual({
      fontStyle: "normal",
      fontWeight: 400,
      fontSize: 10,
      lineHeight: "normal",
      fontFamily: "x",
      marginY: 10,
      marginX: 10,
    });
  });

  test("a normal line-height inside the shorthand is kept", () => {
    expect(declarationsStyle("font: 12px/normal x;").lineHeight).toBe("normal");
  });

  test("a percentage line-height inside the shorthand becomes a ratio", () => {
    expect(declarationsStyle("font: 12px/150% x;").lineHeight).toBe(1.5);
  });
});

describe("text-wrap", () => {
  test.each(["text-wrap", "text-wrap-mode", "white-space-collapse"])("%s: inherit in a later rule resets the white-space a rule set", (property) => {
    expect(styleOf(`.x{white-space:nowrap} .x{${property}:inherit}`)).toEqual({whiteSpace: null});
  });

  test.each(["text-wrap: balance pretty", "text-wrap: wrap nowrap"])("%s has two styles or modes and is dropped", (declaration) => {
    expect(declarationsStyle(declaration)).toEqual({});
    expect(declarationsSummary(declaration)).toBe(ONE_DROPPED);
  });
});
