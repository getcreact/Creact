import {describe, expect, test} from "bun:test";

import {compileDeclarations} from "./support/declaration-diagnostics";
import {declarationsStyle} from "./support/extract";

describe("font-weight", () => {
  test("clamps numbers to 1000", () => {
    expect(declarationsStyle("font-weight: 1200")).toEqual({fontWeight: 1000});
  });
});

describe("font-style", () => {
  test.each([
    ["italic", "italic"],
    ["normal", "normal"],
    ["oblique", "oblique"],
    ["oblique 10deg", "oblique"],
  ])("%s becomes %s", (value, fontStyle) => {
    expect(declarationsStyle(`font-style: ${value}`)).toEqual({fontStyle});
  });
});

describe("word-spacing", () => {
  test.each([
    ["3px", 3],
    ["normal", 0],
    ["2em", 32],
    ["0.25rem", 4],
  ])("%s is %d px", (value, wordSpacing) => {
    expect(declarationsStyle(`word-spacing: ${value}`)).toEqual({wordSpacing});
  });

  test("em follows the rule's own font-size", () => {
    expect(declarationsStyle("font-size: 10px; word-spacing: 0.5em").wordSpacing).toBe(5);
  });

  test("drops percentages", () => {
    expect(compileDeclarations("word-spacing: 10%")).toEqual({style: {}, diagnostics: ["dropped: word-spacing: 10% [unsupported-value]"]});
  });
});

describe("hyphens", () => {
  test.each(["none", "manual", "auto"])("emits %s", (value) => {
    expect(declarationsStyle(`hyphens: ${value}`)).toEqual({hyphens: value});
  });

  test("the -webkit- alias emits the same key", () => {
    expect(declarationsStyle("-webkit-hyphens: auto")).toEqual({hyphens: "auto"});
  });
});

describe("text-align-last", () => {
  test.each(["auto", "start", "end", "left", "right", "center", "justify", "match-parent"])("emits %s", (value) => {
    expect(declarationsStyle(`text-align-last: ${value}`)).toEqual({textAlignLast: value});
  });
});

describe("text-indent", () => {
  test.each([
    ["5px", 5],
    ["2em", 32],
    ["10%", "10%"],
  ])("%s becomes %p", (value, textIndent) => {
    expect(declarationsStyle(`text-indent: ${value}`)).toEqual({textIndent});
  });

  test.each([
    ["2em hanging", 32, "hanging"],
    ["5px each-line", 5, "each-line"],
  ])("%s drops just the keyword", (value, textIndent, keyword) => {
    expect(compileDeclarations(`text-indent: ${value}`)).toEqual({
      style: {textIndent},
      diagnostics: [`dropped: text-indent: ${keyword} [unsupported-value]`],
    });
  });
});

describe("tab-size", () => {
  test.each([
    ["tab-size: 4", 4],
    ["-moz-tab-size: 2", 2],
  ])("%s counts spaces and stays a number", (declaration, tabSize) => {
    expect(declarationsStyle(declaration)).toEqual({tabSize});
  });

  test.each([
    ["20px", "20px"],
    ["2em", "32px"],
    ["0.5rem", "8px"],
  ])("a %s length is a px string", (value, tabSize) => {
    expect(declarationsStyle(`tab-size: ${value}`)).toEqual({tabSize});
  });
});
