import {describe, expect, test} from "bun:test";

import type {CrNumberFormatOptions} from "../src/globals/intl/number/types.js";
import {CrNumberFormat} from "../src/globals/intl/number/number-format.js";

const NBSP = String.fromCharCode(0xa0);
const ACCOUNTING: CrNumberFormatOptions = {style: "currency", currency: "EUR", currencySign: "accounting"};

const RANGE_CASES: Array<[string, CrNumberFormatOptions, number | bigint, number | bigint, string]> = [
  ["en-US", {}, 1, 5, "1–5"],
  ["en-US", {}, 5, 5, "~5"],
  ["en-US", {style: "currency", currency: "USD"}, 1, 5, "$1.00 – $5.00"],
  ["nl-NL", {style: "currency", currency: "EUR"}, 1, 5, `€${NBSP}1,00-5,00`],
  ["de-DE", {style: "currency", currency: "EUR"}, 1, 5, `1,00–5,00${NBSP}€`],
  ["en-US", {style: "unit", unit: "kilometer", unitDisplay: "long"}, 1, 5, "1–5 kilometers"],
  ["ru-RU", {style: "unit", unit: "kilometer", unitDisplay: "long"}, 1, 2, "1–2 километра"],
  ["en-US", {notation: "compact"}, 1000, 5000, "1K – 5K"],
  ["fr-FR", {notation: "compact"}, 1000, 5000, `1–5${NBSP}k`],
  ["en-US", {}, -5, -1, "-5 – -1"],
  ["de-DE", {style: "percent"}, 0.1, 0.5, `10–50${NBSP}%`],
  ["en-US", {style: "percent"}, 0.1, 0.5, "10% – 50%"],
  ["ja-JP", {}, 1, 5, "1～5"],
  ["en-US", ACCOUNTING, -5, -1, "(€5.00–1.00)"],
  ["en-US", {}, 1n, 10n ** 20n, "1–100,000,000,000,000,000,000"],
  ["en-US", {}, 3, 1, "3–1"],
];

describe("CrNumberFormat.formatRange", () => {
  test.each(RANGE_CASES)("%s %j formats %p to %p", (locale, options, start, end, expected) => {
    expect(new CrNumberFormat(locale, options).formatRange(start, end)).toBe(expected);
  });

  test("a NaN range end throws a RangeError", () => {
    expect(() => new CrNumberFormat("en-US").formatRange(Number.NaN, 1)).toThrow(RangeError);
  });

  test("a missing range end throws a TypeError", () => {
    const formatRange = new CrNumberFormat("en-US").formatRange as (start: unknown) => string;

    expect(() => formatRange(1)).toThrow(TypeError);
  });
});

describe("CrNumberFormat.formatRangeToParts", () => {
  test("tags each part with its range source", () => {
    expect(new CrNumberFormat("en-US", {style: "currency", currency: "USD"}).formatRangeToParts(1, 5)).toEqual([
      {type: "currency", value: "$", source: "startRange"},
      {type: "integer", value: "1", source: "startRange"},
      {type: "decimal", value: ".", source: "startRange"},
      {type: "fraction", value: "00", source: "startRange"},
      {type: "literal", value: " – ", source: "shared"},
      {type: "currency", value: "$", source: "endRange"},
      {type: "integer", value: "5", source: "endRange"},
      {type: "decimal", value: ".", source: "endRange"},
      {type: "fraction", value: "00", source: "endRange"},
    ]);
  });
});
