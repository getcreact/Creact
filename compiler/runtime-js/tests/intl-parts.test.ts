import {describe, expect, test} from "bun:test";

import {partsToString, sameParts, tagParts} from "../src/globals/intl/parts.js";

describe("parts", () => {
  const parts = [
    {type: "integer", value: "1"},
    {type: "literal", value: " "},
  ];

  test("partsToString joins the values", () => {
    expect(partsToString(parts)).toBe("1 ");
  });

  test("tagParts adds the source", () => {
    expect(tagParts(parts, "shared")).toEqual([
      {type: "integer", value: "1", source: "shared"},
      {type: "literal", value: " ", source: "shared"},
    ]);
  });

  test("sameParts is false for a different length", () => {
    expect(sameParts(parts, parts.slice(0, 1))).toBe(false);
  });

  test("sameParts is false for a different type", () => {
    expect(
      sameParts(parts, [
        {type: "integer", value: "1"},
        {type: "other", value: " "},
      ]),
    ).toBe(false);
  });

  test("sameParts is false for a different value", () => {
    expect(
      sameParts(parts, [
        {type: "integer", value: "2"},
        {type: "literal", value: " "},
      ]),
    ).toBe(false);
  });

  test("sameParts is true for equal copies", () => {
    expect(
      sameParts(
        parts,
        parts.map((part) => ({...part})),
      ),
    ).toBe(true);
  });
});
