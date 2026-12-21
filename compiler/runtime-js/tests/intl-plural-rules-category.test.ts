import {describe, expect, test} from "bun:test";

import {pluralCategories, pluralCategory, pluralCategoryOfDecimal} from "../src/globals/intl/plural/plural-category.js";

const INTS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 100, 101, 102, 103, 111, 112, 113, 800, 1000, 1000000, 2000000, 1000001];
const DECIMALS = ["0.0", "1.0", "1.5", "2.0", "0.1", "1.10", "2.5", "11.0", "21.0", "0.01", "1.000"];
const LETTER: Record<string, string> = {
  zero: "z",
  one: "o",
  two: "t",
  few: "f",
  many: "m",
  other: "x",
};

const EXPECTED: Record<string, [string, string, string]> = {
  en: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xotfxxxxxxxxxxxxxxxxxotfxxxotfxxxxxxxo"],
  nl: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  de: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  fr: ["ooxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxmmx", "oooxooxxxoo", "xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  es: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxmmx", "xoxxxxxxxxo", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  it: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxmmx", "xxxxxxxxxxx", "xxxxxxxxmxxmxxxxxxxxxxxxxxxxxxxxxmxxxx"],
  pt: ["ooxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxmmx", "oooxooxxxoo", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  "pt-PT": ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxmmx", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  sv: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xooxxxxxxxxxxxxxxxxxxooxxxxooxxxxxxxxo"],
  da: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xooxooxxxoo", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  nb: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xoxxxxxxxxo", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  fi: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  pl: ["mofffmmmmmmmmmmmmmmmmmfffmmmffmmmmmmmm", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  cs: ["xofffxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "mmmmmmmmmmm", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  tr: ["xoxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xoxxxxxxxxo", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  ru: ["mofffmmmmmmmmmmmmmmmmofffmmoffmmmmmmmo", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  uk: ["mofffmmmmmmmmmmmmmmmmofffmmoffmmmmmmmo", "xxxxxxxxxxx", "xxxfxxxxxxxxxxxxxxxxxxxfxxxxxfxxxxxxxx"],
  ja: ["xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  zh: ["xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
  ko: ["xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx", "xxxxxxxxxxx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"],
};

function categoryLetters(lang: string, values: ReadonlyArray<number | string>, type?: "ordinal"): string {
  return values.map((value) => LETTER[pluralCategory(lang, value, type)]).join("");
}

const LANGUAGES = Object.entries(EXPECTED).map(([lang, [ints, decimals, ordinals]]) => ({lang, ints, decimals, ordinals}));

describe("pluralCategory matches CLDR 47", () => {
  test.each(LANGUAGES)("$lang integers", ({lang, ints}) => {
    expect(categoryLetters(lang, INTS)).toBe(ints);
  });

  test.each(LANGUAGES)("$lang decimals", ({lang, decimals}) => {
    expect(categoryLetters(lang, DECIMALS)).toBe(decimals);
  });

  test.each(LANGUAGES)("$lang ordinals", ({lang, ordinals}) => {
    expect(categoryLetters(lang, INTS, "ordinal")).toBe(ordinals);
  });
});

describe("pluralCategory operands", () => {
  test.each([
    ["1", "one"],
    ["1.0", "other"],
    ["-1", "one"],
  ] as const)("the string %p keeps its trailing zeros and is %p", (value, category) => {
    expect(pluralCategory("en", value)).toBe(category);
  });

  test.each([
    [1.0, "one"],
    [1.0004, "one"],
    [1.0005, "other"],
  ] as const)("the number %p rounds to 3 fraction digits and is %p", (value, category) => {
    expect(pluralCategory("en", value)).toBe(category);
  });

  test("minimumFractionDigits makes 1 visible as 1.0", () => {
    expect(pluralCategory("en", 1, "cardinal", {minimumFractionDigits: 1})).toBe("other");
  });

  test("maximumFractionDigits rounds before choosing", () => {
    expect(pluralCategory("en", 1.4, "cardinal", {maximumFractionDigits: 0})).toBe("one");
  });

  test("an exponent in a string is applied", () => {
    expect(pluralCategory("ru", "1e1")).toBe("many");
  });

  test("a Russian fraction is other", () => {
    expect(pluralCategory("ru", "1.5")).toBe("other");
  });

  test.each([Number.NaN, "abc", Number.POSITIVE_INFINITY] as const)("the non-finite value %p is other", (value) => {
    expect(pluralCategory("en", value)).toBe("other");
  });

  test("a negative number uses its absolute value", () => {
    expect(pluralCategory("en", -1)).toBe("one");
  });

  test.each([
    ["ru", "123456789012345678901", "one"],
    ["es", "5000000000000000000000000", "many"],
  ] as const)("the huge %s integer %p uses its exact last digits and is %p", (lang, value, category) => {
    expect(pluralCategory(lang, value)).toBe(category);
  });
});

describe("pluralCategory locales", () => {
  test.each([
    ["pt-BR", 0, "one"],
    ["pt-PT", 0, "other"],
    ["nl-BE", 1, "one"],
    ["xx", 1, "one"],
  ] as const)("%p picks its region or language rules for %p", (locale, value, category) => {
    expect(pluralCategory(locale, value)).toBe(category);
  });
});

describe("compact exponents", () => {
  test.each([
    ["fr", "2", 6, "many"],
    ["fr", "1.5", 6, "one"],
    ["es", "2", 3, "other"],
  ] as const)("%s %p with exponent %p is %p", (lang, value, exponent, category) => {
    expect(pluralCategory(lang, value, "cardinal", {exponent})).toBe(category);
  });

  test.each(["es", "fr"])("pluralCategoryOfDecimal selects the %s many for 2 million", (lang) => {
    expect(pluralCategoryOfDecimal(lang, {negative: false, digits: "2", exponent: 0}, 0, "cardinal", 6)).toBe("many");
  });
});

describe("pluralCategoryOfDecimal", () => {
  test.each([
    [0, "one"],
    [1, "other"],
  ] as const)("1 shown with %p fraction digits is %p", (fractionDigits, category) => {
    expect(pluralCategoryOfDecimal("en", {negative: false, digits: "1", exponent: 0}, fractionDigits)).toBe(category);
  });
});

describe("pluralCategories", () => {
  test.each([
    ["fr", undefined, ["one", "many", "other"]],
    ["ru", undefined, ["one", "few", "many", "other"]],
    ["cs", undefined, ["one", "few", "many", "other"]],
    ["en", "ordinal", ["one", "two", "few", "other"]],
    ["ja", undefined, ["other"]],
  ] as const)("%s %p lists %p in CLDR order", (lang, type, categories) => {
    expect(pluralCategories(lang, type)).toEqual([...categories]);
  });
});
