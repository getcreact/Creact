import {describe, expect, test} from "bun:test";

import {CrPluralRules} from "../src/globals/intl/plural/plural-rules.js";

type CrPluralRulesInit = NonNullable<ConstructorParameters<typeof CrPluralRules>[1]>;

describe("CrPluralRules.select", () => {
  test.each([
    ["en", {}, 1, "one"],
    ["en", {minimumSignificantDigits: 2}, 1, "other"],
    ["en", {maximumFractionDigits: 0}, 1.4, "one"],
    ["en", {maximumFractionDigits: 0}, 0.6, "one"],
    ["en", {minimumFractionDigits: 1}, 1, "other"],
    ["en", {type: "ordinal"}, 22, "two"],
    ["pt-PT", {}, 0, "other"],
    ["pt", {}, 0, "one"],
    ["en", {}, Number.POSITIVE_INFINITY, "other"],
  ] as Array<[string, CrPluralRulesInit, number, ReturnType<CrPluralRules["select"]>]>)("%s %j selects %p as %p", (locale, options, value, category) => {
    expect(new CrPluralRules(locale, options).select(value)).toBe(category);
  });

  test("converts a string with ToNumber", () => {
    expect(new CrPluralRules("en").select("1")).toBe("one");
  });

  test("a BigInt throws a TypeError", () => {
    expect(() => new CrPluralRules("en").select(1n)).toThrow(TypeError);
  });

  test("a wrong receiver throws a TypeError", () => {
    expect(() => CrPluralRules.prototype.select.call({}, 1)).toThrow(TypeError);
  });
});

describe("CrPluralRules.selectRange", () => {
  test.each([
    ["en", 1, 5, "other"],
    ["en", 0, 1, "other"],
    ["nl", 0, 1, "one"],
    ["fr", 0, 1, "one"],
    ["es", 1, 1, "other"],
    ["ru", 1, 2, "few"],
    ["ru", 1, 5, "many"],
    ["ru", 0, 21, "one"],
    ["fr", 1, 1000000, "other"],
  ] as const)("%s %p to %p follows the CLDR plural range %p", (locale, start, end, category) => {
    expect(new CrPluralRules(locale).selectRange(start, end)).toBe(category);
  });

  test("a NaN start throws a RangeError", () => {
    expect(() => new CrPluralRules("en").selectRange(Number.NaN, 1)).toThrow(RangeError);
  });

  test("a missing end throws a TypeError", () => {
    const selectRange = new CrPluralRules("en").selectRange as (start: unknown) => string;

    expect(() => selectRange(1)).toThrow(TypeError);
  });

  test("BigInt ends throw a TypeError", () => {
    expect(() => new CrPluralRules("en").selectRange(1n, 2n)).toThrow(TypeError);
  });

  test("ignores an overridden select", () => {
    const rules = new CrPluralRules("fr");
    rules.select = () => "other";

    expect(rules.selectRange(0, 1)).toBe("one");
  });
});

describe("CrPluralRules.resolvedOptions", () => {
  test("reports the defaults and the categories", () => {
    expect(new CrPluralRules("en", {type: "ordinal"}).resolvedOptions()).toEqual({
      locale: "en",
      type: "ordinal",
      notation: "standard",
      minimumIntegerDigits: 1,
      minimumFractionDigits: 0,
      maximumFractionDigits: 3,
      pluralCategories: ["one", "two", "few", "other"],
      roundingIncrement: 1,
      roundingMode: "halfExpand",
      roundingPriority: "auto",
      trailingZeroDisplay: "auto",
    });
  });

  test("significant digits replace the fraction digits", () => {
    const resolved = new CrPluralRules("en", {minimumSignificantDigits: 2}).resolvedOptions();

    expect([resolved.minimumSignificantDigits, resolved.maximumSignificantDigits]).toEqual([2, 21]);
    expect("minimumFractionDigits" in resolved).toBe(false);
  });

  test("lists the categories of the locale", () => {
    expect(new CrPluralRules("fr").resolvedOptions().pluralCategories).toEqual(["one", "many", "other"]);
  });

  test("keeps the requested locale", () => {
    expect(new CrPluralRules("nl-BE").resolvedOptions().locale).toBe("nl-BE");
  });

  test("reports the notation", () => {
    expect(new CrPluralRules("en", {notation: "compact"}).resolvedOptions().notation).toBe("compact");
  });

  test("compact notation uses the compact digit defaults", () => {
    const resolved = new CrPluralRules("en", {notation: "compact"}).resolvedOptions();

    expect([resolved.minimumSignificantDigits, resolved.maximumSignificantDigits, resolved.roundingPriority]).toEqual([1, 2, "morePrecision"]);
  });
});

describe("CrPluralRules notation", () => {
  test.each([
    ["compact", 1_200_000, "many"],
    ["compact", 1_500, "other"],
    ["scientific", 1_200_000, "many"],
    ["engineering", 1_200_000, "many"],
    ["standard", 1_200_000, "other"],
  ] as const)("%s notation selects %p in French as %s", (notation, value, category) => {
    expect(new CrPluralRules("fr", {notation}).select(value)).toBe(category);
  });

  test("compact notation keeps one for a single unit", () => {
    expect(new CrPluralRules("fr", {notation: "compact"}).select(1)).toBe("one");
  });
});

describe("CrPluralRules errors", () => {
  test.each([{type: "x"}, {minimumFractionDigits: 5, maximumFractionDigits: 2}, {roundingIncrement: 3}, {maximumSignificantDigits: 0}] as CrPluralRulesInit[])(
    "the option %j throws a RangeError",
    (options) => {
      expect(() => new CrPluralRules("en", options)).toThrow(RangeError);
    },
  );

  test("null options throw a TypeError", () => {
    expect(() => new CrPluralRules("en", null as unknown as undefined)).toThrow(TypeError);
  });

  test("a malformed tag throws a RangeError", () => {
    expect(() => new CrPluralRules("not a tag")).toThrow(RangeError);
  });

  test("a malformed tag is reported before null options", () => {
    expect(() => new CrPluralRules("not a tag", null as unknown as undefined)).toThrow(RangeError);
  });
});

describe("CrPluralRules.supportedLocalesOf", () => {
  test("drops unknown locales", () => {
    expect(CrPluralRules.supportedLocalesOf(["nl-BE", "xx", "en-US", "tlh"])).toEqual(["nl-BE", "en-US"]);
  });
});
