import {describe, expect, test} from "bun:test";

import {hasUaDefault} from "../src/cascade/ua-defaults";
import {declarationsStyle, declarationsSummary} from "./support/extract";

const KEYWORDS = ["inherit", "initial", "unset", "revert", "revert-layer"];

const RESET_KEYWORDS: ReadonlySet<string> = new Set(["inherit", "initial", "unset"]);

const INHERITED = ["color", "font-family", "font-size", "font-weight", "letter-spacing", "line-height", "text-align", "text-shadow", "text-transform", "white-space"];

const NOT_INHERITED = [
  "background-color",
  "width",
  "height",
  "padding-top",
  "margin-top",
  "display",
  "position",
  "flex-direction",
  "align-items",
  "justify-content",
  "gap",
  "opacity",
  "border-color",
  "border-width",
  "border-radius",
  "outline-color",
  "outline-style",
  "outline-offset",
  "object-fit",
  "object-position",
  "pointer-events",
  "appearance",
  "visibility",
  "cursor",
  "z-index",
  "tab-size",
  "user-select",
  "word-break",
  "overflow-wrap",
  "text-decoration-line",
  "text-decoration-color",
  "transition",
  "animation",
  "box-shadow",
  "background-image",
  "padding-x",
  "margin-y",
];

const PROPERTIES = [...INHERITED, ...NOT_INHERITED];

const UNSUPPORTED_VALUE = "dropped 1 unsupported features (1 unsupported values)";

function keepsReset(prop: string, keyword: string): boolean {
  return RESET_KEYWORDS.has(keyword) && hasUaDefault(prop);
}

function keywordStyle(property: string, keyword: string): Record<string, unknown> {
  return declarationsStyle(`${property}: ${keyword}`);
}

function keywordSummary(property: string, keyword: string): string | null {
  return declarationsSummary(`${property}: ${keyword}`);
}

describe("CSS-wide keywords never reach the style table as a value", () => {
  const cases = PROPERTIES.flatMap((property) => KEYWORDS.map((keyword) => [property, keyword] as const));

  test.each(cases)("%s: %s emits at most a reset of a UA default", (property, keyword) => {
    const props = keywordStyle(property, keyword);

    expect(Object.values(props).filter((value) => value !== null)).toEqual([]);
    expect(Object.keys(props).filter((prop) => !keepsReset(prop, keyword))).toEqual([]);
  });

  test.each([
    ["color", "INHERIT", {color: null}],
    ["font-family", "Inherit", {fontFamily: null}],
    ["appearance", "UNSET", {}],
  ])("%s: %s is recognised in any case", (property, keyword, expected) => {
    expect(keywordStyle(property, keyword)).toEqual(expected);
  });
});

describe("which keywords are reported", () => {
  test.each(INHERITED)("%s: inherit is honoured by omission, not reported", (property) => {
    expect(keywordSummary(property, "inherit")).toBeNull();
  });

  test.each(NOT_INHERITED)("%s: inherit is reported as a drop", (property) => {
    expect(keywordSummary(property, "inherit")).toBe(UNSUPPORTED_VALUE);
  });

  test.each(PROPERTIES)("%s: unset is a silent omission", (property) => {
    expect(keywordSummary(property, "unset")).toBeNull();
  });

  test.each(NOT_INHERITED)("%s: initial is a silent omission", (property) => {
    expect(keywordSummary(property, "initial")).toBeNull();
  });

  const inheritedRollbacks = INHERITED.flatMap((property) => ["initial", "revert", "revert-layer"].map((keyword) => [property, keyword] as const));

  test.each(inheritedRollbacks)("%s: %s is reported, omission would inherit", (property, keyword) => {
    expect(keywordSummary(property, keyword)).toBe(UNSUPPORTED_VALUE);
  });
});
