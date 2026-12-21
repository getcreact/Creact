import {describe, expect, test} from "bun:test";

import type {CrRoundingMode} from "../src/globals/intl/number/types.js";
import {ROUNDING_MODES, roundDecimal} from "../src/globals/intl/number/decimal-rounding.js";
import {finiteDecimal, plainDecimal} from "./support/finite-decimal.js";

function rounded(text: string, magnitude: number, mode: CrRoundingMode, increment?: number): string {
  return plainDecimal(roundDecimal(finiteDecimal(text), magnitude, mode, increment));
}

const MODE_TABLE: Record<CrRoundingMode, string[]> = {
  ceil: ["3", "-2", "3", "3", "4", "-3"],
  floor: ["2", "-3", "2", "2", "3", "-4"],
  expand: ["3", "-3", "3", "3", "4", "-4"],
  trunc: ["2", "-2", "2", "2", "3", "-3"],
  halfCeil: ["3", "-2", "2", "3", "4", "-3"],
  halfFloor: ["2", "-3", "2", "3", "3", "-4"],
  halfExpand: ["3", "-3", "2", "3", "4", "-4"],
  halfTrunc: ["2", "-2", "2", "3", "3", "-3"],
  halfEven: ["2", "-2", "2", "3", "4", "-4"],
};
const MODE_INPUTS = ["2.5", "-2.5", "2.4", "2.6", "3.5", "-3.5"];

const INCREMENT_CASES: [string, number, CrRoundingMode, string][] = [
  ["1.23", 5, "halfExpand", "1.25"],
  ["1.23", 5, "trunc", "1.2"],
  ["1.275", 5, "halfExpand", "1.3"],
  ["1.275", 5, "halfEven", "1.3"],
  ["1.275", 5, "halfTrunc", "1.25"],
  ["1.225", 5, "halfEven", "1.2"],
  ["1.3", 5, "halfExpand", "1.3"],
  ["1.3", 5, "expand", "1.3"],
  ["1.23", 25, "halfExpand", "1.25"],
  ["1.275", 25, "halfExpand", "1.25"],
  ["1.3", 25, "halfExpand", "1.25"],
  ["1.3", 25, "ceil", "1.5"],
  ["1.125", 25, "halfEven", "1"],
  ["1.375", 25, "halfEven", "1.5"],
  ["1.23", 50, "halfExpand", "1"],
  ["1.25", 50, "halfExpand", "1.5"],
  ["1.25", 50, "halfEven", "1"],
  ["1.75", 50, "halfEven", "2"],
  ["1.3", 50, "expand", "1.5"],
  ["1.23", 100, "halfExpand", "1"],
  ["1.5", 100, "halfExpand", "2"],
  ["1.5", 100, "halfEven", "2"],
  ["2.5", 100, "halfEven", "2"],
  ["-1.23", 5, "ceil", "-1.2"],
  ["-1.23", 5, "floor", "-1.25"],
  ["0.01", 5, "halfExpand", "0"],
  ["0.01", 5, "expand", "0.05"],
  ["1200", 5, "halfExpand", "1200"],
];

describe("roundDecimal", () => {
  test.each([...ROUNDING_MODES])("%s at the units digit", (mode) => {
    expect(MODE_INPUTS.map((text) => rounded(text, 0, mode))).toEqual(MODE_TABLE[mode]);
  });

  test("a carry into a new digit gives a normalized decimal", () => {
    expect(roundDecimal(finiteDecimal("9.99"), -1, "halfExpand")).toEqual({negative: false, digits: "1", exponent: 1});
  });

  test.each([
    ["0.95", -1, "halfExpand", "1"],
    ["199.5", 0, "halfEven", "200"],
    ["1.2345", -3, "halfEven", "1.234"],
    ["1.2355", -3, "halfEven", "1.236"],
  ] as const)("%p at magnitude %p (%s) carries to %p", (text, magnitude, mode, expected) => {
    expect(rounded(text, magnitude, mode)).toBe(expected);
  });

  test.each(["halfExpand", "ceil"] as const)("rounding -0.4 to zero with %s keeps the sign", (mode) => {
    expect(roundDecimal(finiteDecimal("-0.4"), 0, mode)).toEqual({negative: true, digits: "", exponent: 0});
  });

  test.each([
    ["0.004", "halfExpand", "0"],
    ["0.004", "expand", "0.1"],
    ["-0.004", "floor", "-0.1"],
    ["0.004", "ceil", "0.1"],
    ["0.004", "trunc", "0"],
  ] as const)("%p below half a tenth rounds with %s to %p", (text, mode, expected) => {
    expect(rounded(text, -1, mode)).toBe(expected);
  });

  test.each([
    ["0.5", 0, "halfEven", "0"],
    ["0.5", 0, "halfExpand", "1"],
    ["0.5", 0, "halfTrunc", "0"],
    ["5", 1, "halfEven", "0"],
    ["5", 1, "halfExpand", "10"],
    ["5", 1, "halfTrunc", "0"],
    ["0.51", 0, "halfEven", "1"],
    ["0.49", 0, "halfExpand", "0"],
  ] as const)("%p with no kept digits at magnitude %p rounds with %s to %p", (text, magnitude, mode, expected) => {
    expect(rounded(text, magnitude, mode)).toBe(expected);
  });

  test.each([
    ["1200", 2, "halfExpand", undefined],
    ["1200", -3, "expand", undefined],
    ["1200", 0, "expand", 100],
    ["0", 0, "expand", 5],
  ] as const)("%p at magnitude %p (%s, increment %p) returns the same object", (text, magnitude, mode, increment) => {
    const decimal = finiteDecimal(text);

    expect(roundDecimal(decimal, magnitude, mode, increment)).toBe(decimal);
  });

  test.each([
    ["1234567890123456789012345678901234567890.5", "1234567890123456789012345678901234567890"],
    ["1234567890123456789012345678901234567891.5", "1234567890123456789012345678901234567892"],
  ])("the 40-digit value %p rounds half even to %p", (text, expected) => {
    expect(rounded(text, 0, "halfEven")).toBe(expected);
  });
});

describe("roundDecimal with an increment", () => {
  test.each(INCREMENT_CASES)("%p to increment %p (%s) at hundredths", (text, increment, mode, expected) => {
    expect(rounded(text, -2, mode, increment)).toBe(expected);
  });

  test.each([...ROUNDING_MODES])("the factors of ten in an increment move the magnitude under %s", (mode) => {
    const decimal = finiteDecimal("1.275");

    expect(roundDecimal(decimal, -2, mode, 10)).toEqual(roundDecimal(decimal, -1, mode));
    expect(roundDecimal(decimal, -3, mode, 100)).toEqual(roundDecimal(decimal, -1, mode));
    expect(roundDecimal(decimal, -3, mode, 50)).toEqual(roundDecimal(decimal, -2, mode, 5));
  });

  test.each([
    ["1.23", -2, 100, {negative: false, digits: "1", exponent: 0}],
    ["-0.01", -2, 5, {negative: true, digits: "", exponent: 0}],
    ["70", 0, 25, {negative: false, digits: "75", exponent: 0}],
  ] as const)("%p at magnitude %p with increment %p is normalized", (text, magnitude, increment, expected) => {
    expect(roundDecimal(finiteDecimal(text), magnitude, "halfExpand", increment)).toEqual(expected);
  });
});
