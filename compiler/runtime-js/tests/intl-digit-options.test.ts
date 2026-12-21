import {describe, expect, test} from "bun:test";

import {decimalDigits} from "../src/globals/intl/number/decimal.js";
import type {CrDigitOptions} from "../src/globals/intl/number/types.js";
import {DEFAULT_DIGITS, readDigitOptions, resolvedDigits, resolvedRounding} from "../src/globals/intl/number/digit-options.js";
import {roundNumeric} from "../src/globals/intl/number/digit-rounding.js";
import {finiteDecimal} from "./support/finite-decimal.js";

function digitOptionsOf(options: Record<string, unknown>, notation = "standard"): CrDigitOptions {
  return readDigitOptions(options, 0, 3, notation);
}

function rounded(value: string, options: Record<string, unknown>): string {
  const result = roundNumeric(finiteDecimal(value), digitOptionsOf(options));
  const {integer, fraction} = decimalDigits(result.value, result.fractionDigits);
  const sign = result.value.negative ? "-" : "";

  return fraction === "" ? `${sign}${integer}` : `${sign}${integer}.${fraction}`;
}

describe("readDigitOptions", () => {
  test("no options give the defaults", () => {
    expect(digitOptionsOf({})).toEqual(DEFAULT_DIGITS);
  });

  test("only a minimum fraction lifts the maximum", () => {
    const digits = digitOptionsOf({minimumFractionDigits: 5});

    expect([digits.minimumFractionDigits, digits.maximumFractionDigits]).toEqual([5, 5]);
  });

  test("only a maximum fraction lowers the default minimum", () => {
    const digits = readDigitOptions({maximumFractionDigits: 1}, 2, 2, "standard");

    expect([digits.minimumFractionDigits, digits.maximumFractionDigits]).toEqual([1, 1]);
  });

  test("a minimum fraction above the maximum throws", () => {
    expect(() => digitOptionsOf({minimumFractionDigits: 3, maximumFractionDigits: 1})).toThrow(RangeError);
  });

  test("significant digits win under auto", () => {
    expect(digitOptionsOf({maximumSignificantDigits: 3, maximumFractionDigits: 1})).toMatchObject({
      roundingType: "significantDigits",
      minimumSignificantDigits: 1,
      maximumSignificantDigits: 3,
      minimumFractionDigits: 0,
      maximumFractionDigits: 0,
    });
  });

  test("a maximum significant below the minimum throws", () => {
    expect(() => digitOptionsOf({minimumSignificantDigits: 3, maximumSignificantDigits: 2})).toThrow(RangeError);
  });

  test.each(["morePrecision", "lessPrecision"])("%s fills both ranges", (roundingPriority) => {
    expect(digitOptionsOf({roundingPriority, maximumSignificantDigits: 2})).toMatchObject({
      roundingType: roundingPriority,
      maximumSignificantDigits: 2,
      maximumFractionDigits: 3,
    });
  });

  test("compact without digit options rounds to 1..2 significant digits", () => {
    expect(digitOptionsOf({}, "compact")).toMatchObject({
      minimumSignificantDigits: 1,
      maximumSignificantDigits: 2,
      roundingType: "morePrecision",
      computedRoundingPriority: "morePrecision",
    });
  });

  test("compact with a fraction option rounds by fraction digits", () => {
    expect(digitOptionsOf({maximumFractionDigits: 1}, "compact").roundingType).toBe("fractionDigits");
  });

  test.each([{roundingIncrement: 3}, {roundingIncrement: 5, maximumFractionDigits: 2}])("the increment in %j throws a RangeError", (options) => {
    expect(() => digitOptionsOf(options)).toThrow(RangeError);
  });

  test("an increment with significant digits throws a TypeError", () => {
    expect(() => digitOptionsOf({roundingIncrement: 5, maximumSignificantDigits: 2})).toThrow(TypeError);
  });

  test("an allowed increment with equal fraction digits is kept", () => {
    expect(digitOptionsOf({roundingIncrement: 5, minimumFractionDigits: 2, maximumFractionDigits: 2}).roundingIncrement).toBe(5);
  });

  test("a non-1 increment makes the maximum fraction default equal the minimum", () => {
    const digits = digitOptionsOf({roundingIncrement: 5});

    expect([digits.minimumFractionDigits, digits.maximumFractionDigits]).toEqual([0, 0]);
  });

  test.each([{minimumIntegerDigits: 22}, {roundingMode: "sideways"}])("%j throws a RangeError", (options) => {
    expect(() => digitOptionsOf(options)).toThrow(RangeError);
  });
});

describe("roundNumeric", () => {
  test.each([
    ["1.005", "halfExpand", "1.01"],
    ["1.005", "halfEven", "1"],
    ["1.015", "halfEven", "1.02"],
    ["1.009", "trunc", "1"],
  ])("%p with %s at 2 fraction digits is %p", (value, roundingMode, expected) => {
    expect(rounded(value, {maximumFractionDigits: 2, roundingMode})).toBe(expected);
  });

  test("rounding up to a new magnitude re-reads the fraction digits", () => {
    expect(rounded("9.99", {maximumSignificantDigits: 2})).toBe("10");
  });

  test("zero keeps minimumSignificantDigits - 1 fraction digits", () => {
    expect(rounded("0", {minimumSignificantDigits: 3})).toBe("0.00");
  });

  test.each([
    ["1.23", 5, "1.25"],
    ["1.76", 50, "2.00"],
  ])("%p snaps to the nearest multiple of increment %p as %p", (value, roundingIncrement, expected) => {
    expect(rounded(value, {minimumFractionDigits: 2, maximumFractionDigits: 2, roundingIncrement})).toBe(expected);
  });

  test.each([
    ["morePrecision", "1.235"],
    ["lessPrecision", "1.2"],
  ])("%s picks %p for 1.2345", (roundingPriority, expected) => {
    expect(rounded("1.2345", {maximumSignificantDigits: 2, maximumFractionDigits: 3, roundingPriority})).toBe(expected);
  });

  test.each([
    ["2.00", "2"],
    ["2.5", "2.50"],
  ])("stripIfInteger shows %p as %p", (value, expected) => {
    expect(rounded(value, {minimumFractionDigits: 2, trailingZeroDisplay: "stripIfInteger"})).toBe(expected);
  });

  test.each([
    ["floor", "-1.3"],
    ["ceil", "-1.2"],
  ])("%s rounds -1.25 to %p", (roundingMode, expected) => {
    expect(rounded("-1.25", {maximumFractionDigits: 1, roundingMode})).toBe(expected);
  });
});

describe("resolved options", () => {
  test("resolvedDigits omits the fraction pair under significant rounding", () => {
    expect(resolvedDigits(digitOptionsOf({maximumSignificantDigits: 2}))).toEqual({
      minimumIntegerDigits: 1,
      minimumSignificantDigits: 1,
      maximumSignificantDigits: 2,
    });
  });

  test("resolvedDigits omits the significant pair under fraction rounding", () => {
    expect(resolvedDigits(digitOptionsOf({}))).toEqual({
      minimumIntegerDigits: 1,
      minimumFractionDigits: 0,
      maximumFractionDigits: 3,
    });
  });

  test("resolvedDigits has both pairs under morePrecision", () => {
    expect(Object.keys(resolvedDigits(digitOptionsOf({roundingPriority: "morePrecision"})))).toEqual([
      "minimumIntegerDigits",
      "minimumFractionDigits",
      "maximumFractionDigits",
      "minimumSignificantDigits",
      "maximumSignificantDigits",
    ]);
  });

  test("resolvedRounding reports the computed rounding priority", () => {
    expect(resolvedRounding(digitOptionsOf({}, "compact"))).toEqual({
      roundingIncrement: 1,
      roundingMode: "halfExpand",
      roundingPriority: "morePrecision",
      trailingZeroDisplay: "auto",
    });
  });
});
