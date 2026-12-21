import {describe, expect, test} from "bun:test";

import {decimalDigits, magnitudeOf, sameDecimal, shiftDecimal} from "../src/globals/intl/number/decimal.js";
import {finiteDecimal} from "./support/finite-decimal.js";

describe("magnitudeOf", () => {
  test.each([
    ["0", 0],
    ["123.4", 2],
    ["0.0012", -3],
    ["1", 0],
    ["1e21", 21],
  ])("the leading digit of %p is at power %p", (text, magnitude) => {
    expect(magnitudeOf(finiteDecimal(text))).toBe(magnitude);
  });
});

describe("shiftDecimal", () => {
  test("returns zero unchanged", () => {
    const zero = finiteDecimal("0");

    expect(shiftDecimal(zero, 3)).toBe(zero);
  });

  test.each([
    ["1.5", 2, "150"],
    ["-1.5", -2, "-0.015"],
  ])("shifts %p by %p places to %p", (text, places, expected) => {
    expect(shiftDecimal(finiteDecimal(text), places)).toEqual(finiteDecimal(expected));
  });
});

describe("sameDecimal", () => {
  test.each([
    ["1.50", "1.5"],
    ["15e-1", "1.5"],
  ])("%p and %p are the same value", (left, right) => {
    expect(sameDecimal(finiteDecimal(left), finiteDecimal(right))).toBe(true);
  });

  test.each([
    ["1.5", "-1.5"],
    ["1.5", "15"],
    ["1.5", "1.6"],
    ["0", "-0"],
  ])("%p and %p differ in value or sign", (left, right) => {
    expect(sameDecimal(finiteDecimal(left), finiteDecimal(right))).toBe(false);
  });
});

describe("decimalDigits", () => {
  test.each([
    ["1200", 0, "1200", ""],
    ["12.34", 0, "12", "34"],
    ["0.0012", 0, "0", "0012"],
    ["0.5", 0, "0", "5"],
    ["0", 0, "0", ""],
    ["0", 2, "0", "00"],
    ["1.5", 3, "1", "500"],
    ["1.2345", 2, "1", "2345"],
    ["7", 1, "7", "0"],
  ])("%p with at least %p fraction digits splits into %p and %p", (text, minimumFraction, integer, fraction) => {
    expect(decimalDigits(finiteDecimal(text), minimumFraction)).toEqual({integer, fraction});
  });
});
