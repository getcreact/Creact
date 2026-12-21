import {describe, expect, test} from "bun:test";

import type {CrNumberFormatOptions} from "../src/globals/intl/number/types.js";
import {CrNumberFormat} from "../src/globals/intl/number/number-format.js";

const NBSP = String.fromCharCode(0xa0);

describe("CrNumberFormat.resolvedOptions", () => {
  test("currency options take their fraction digits from the currency", () => {
    const options: CrNumberFormatOptions = {style: "currency", currency: "eur", currencyDisplay: "name", currencySign: "accounting"};

    expect(new CrNumberFormat("de-DE", options).resolvedOptions()).toEqual({
      locale: "de-DE",
      numberingSystem: "latn",
      style: "currency",
      currency: "EUR",
      currencyDisplay: "name",
      currencySign: "accounting",
      minimumIntegerDigits: 1,
      minimumFractionDigits: 2,
      maximumFractionDigits: 2,
      useGrouping: "auto",
      notation: "standard",
      signDisplay: "auto",
      roundingIncrement: 1,
      roundingMode: "halfExpand",
      roundingPriority: "auto",
      trailingZeroDisplay: "auto",
    });
  });

  test("a currency without minor units resolves zero fraction digits", () => {
    expect(new CrNumberFormat("en", {style: "currency", currency: "JPY"}).resolvedOptions().maximumFractionDigits).toBe(0);
  });

  test("compact notation lists both digit pairs in spec order", () => {
    expect(Object.keys(new CrNumberFormat("en", {notation: "compact"}).resolvedOptions())).toEqual([
      "locale",
      "numberingSystem",
      "style",
      "minimumIntegerDigits",
      "minimumFractionDigits",
      "maximumFractionDigits",
      "minimumSignificantDigits",
      "maximumSignificantDigits",
      "useGrouping",
      "notation",
      "compactDisplay",
      "signDisplay",
      "roundingIncrement",
      "roundingMode",
      "roundingPriority",
      "trailingZeroDisplay",
    ]);
  });

  test("compact notation defaults to min2 grouping and morePrecision", () => {
    const compact = new CrNumberFormat("en", {notation: "compact"}).resolvedOptions();

    expect([compact.useGrouping, compact.roundingPriority]).toEqual(["min2", "morePrecision"]);
  });

  test("significant digits leave out the fraction digits", () => {
    const options: CrNumberFormatOptions = {style: "unit", unit: "kilometer-per-hour", maximumSignificantDigits: 3, useGrouping: "min2"};
    const resolved = new CrNumberFormat("en", options).resolvedOptions();

    expect(resolved.minimumFractionDigits).toBeUndefined();
    expect(resolved.maximumSignificantDigits).toBe(3);
    expect(resolved.unit).toBe("kilometer-per-hour");
  });

  test.each([
    ["nl-BE-u-nu-latn", "nl-BE-u-nu-latn"],
    ["en-u-nu-arab", "en"],
    ["nb-NO", "nb-NO"],
  ])("the locale %p resolves to %p", (locale, expected) => {
    expect(new CrNumberFormat(locale).resolvedOptions().locale).toBe(expected);
  });

  test("an unsupported numbering system resolves to latn", () => {
    expect(new CrNumberFormat("en-u-nu-arab").resolvedOptions().numberingSystem).toBe("latn");
  });

  test("the first supported locale of a list is used", () => {
    expect(new CrNumberFormat(["tlh", "de-AT"]).resolvedOptions().locale).toBe("de-AT");
  });

  test.each([
    [true, "always"],
    [false, false],
    ["true", "auto"],
  ] as const)("useGrouping %p resolves to %p", (useGrouping, expected) => {
    expect(new CrNumberFormat("en", {useGrouping: useGrouping as CrNumberFormatOptions["useGrouping"]}).resolvedOptions().useGrouping).toBe(expected);
  });
});

describe("CrNumberFormat option errors", () => {
  test.each([{style: "currency"}, {style: "unit"}] as CrNumberFormatOptions[])("%j without its currency or unit throws a TypeError", (options) => {
    expect(() => new CrNumberFormat("en", options)).toThrow(TypeError);
  });

  test("null options throw a TypeError", () => {
    expect(() => new CrNumberFormat("en", null as unknown as undefined)).toThrow(TypeError);
  });

  test.each([
    {style: "money" as "decimal"},
    {style: "currency", currency: "EURO"},
    {style: "unit", unit: "furlong"},
    {style: "unit", unit: "kilometer-per-furlong"},
    {currencyDisplay: "full" as "name"},
    {notation: "fancy" as "compact"},
    {signDisplay: "sometimes" as "always"},
    {useGrouping: "min3" as "min2"},
    {minimumIntegerDigits: 0},
    {maximumFractionDigits: 101},
    {minimumFractionDigits: 3, maximumFractionDigits: 1},
    {maximumSignificantDigits: 22},
    {roundingIncrement: 3},
    {roundingIncrement: 5, minimumFractionDigits: 1, maximumFractionDigits: 2},
    {roundingMode: "up"},
    {roundingPriority: "most" as "auto"},
    {numberingSystem: "x"},
  ] as CrNumberFormatOptions[])("%j throws a RangeError", (options) => {
    expect(() => new CrNumberFormat("en", options)).toThrow(RangeError);
  });

  test("a rounding increment with significant digits throws a TypeError", () => {
    expect(() => new CrNumberFormat("en", {roundingIncrement: 5, maximumSignificantDigits: 2})).toThrow(TypeError);
  });

  test("a malformed locale tag throws a RangeError", () => {
    expect(() => new CrNumberFormat("not a tag!")).toThrow(RangeError);
  });

  test("the locale list is checked before the options object", () => {
    expect(() => new CrNumberFormat("en-!!", null as unknown as undefined)).toThrow(RangeError);
  });

  test("a well-formed unknown currency formats with its code", () => {
    expect(new CrNumberFormat("en", {style: "currency", currency: "xyz"}).format(1)).toBe(`XYZ${NBSP}1.00`);
  });
});

describe("CrNumberFormat.format getter", () => {
  test("a detached format still formats", () => {
    const {format} = new CrNumberFormat("en-US");

    expect(format(1234)).toBe("1,234");
  });

  test("every read returns the same bound function", () => {
    const numberFormat = new CrNumberFormat("en-US");

    expect(numberFormat.format).toBe(numberFormat.format);
  });

  test("the bound function works as a map callback", () => {
    expect(["1", "2"].map(new CrNumberFormat("en-US").format)).toEqual(["1", "2"]);
  });
});

describe("CrNumberFormat.supportedLocalesOf", () => {
  test("drops unknown locales", () => {
    expect(CrNumberFormat.supportedLocalesOf(["nl-BE", "tlh", "en"])).toEqual(["nl-BE", "en"]);
  });
});
