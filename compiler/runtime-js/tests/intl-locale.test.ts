import {describe, expect, test} from "bun:test";

import {CrLocale} from "../src/globals/intl/locale/intl-locale.js";
import {crGetCanonicalLocales, crSupportedValuesOf} from "../src/globals/intl/locale/supported-values.js";

const LIKELY_SUBTAGS: Array<[string, string, string]> = [
  ["en", "en-Latn-US", "en"],
  ["und", "en-Latn-US", "en"],
  ["nl-NL", "nl-Latn-NL", "nl"],
  ["de", "de-Latn-DE", "de"],
  ["en-GB", "en-Latn-GB", "en-GB"],
  ["ja", "ja-Jpan-JP", "ja"],
  ["zh-TW", "zh-Hant-TW", "zh-TW"],
  ["zh-Hant", "zh-Hant-TW", "zh-TW"],
  ["pt-BR", "pt-Latn-BR", "pt"],
  ["sr", "sr-Cyrl-RS", "sr"],
  ["en-US-u-hc-h23", "en-Latn-US-u-hc-h23", "en-u-hc-h23"],
  ["und-JP", "ja-Jpan-JP", "ja"],
  ["sw", "sw-Latn-TZ", "sw"],
  ["und-Hant-CN", "yue-Hant-CN", "yue-Hant-CN"],
  ["und-Latn-JP", "en-Latn-JP", "en-JP"],
  ["zh-HK", "zh-Hant-HK", "zh-HK"],
  ["pa-PK", "pa-Arab-PK", "pa-PK"],
  ["en-ZZ", "en-Latn-US", "en"],
  ["xx-JP", "xx-JP", "xx-JP"],
  ["und-419", "es-Latn-419", "es-419"],
  ["und-CS", "sr-Cyrl-RS", "sr"],
  ["sr-ME", "sr-Latn-ME", "sr-ME"],
  ["az-IR", "az-Arab-IR", "az-IR"],
];

describe("crGetCanonicalLocales", () => {
  test.each([
    ["iw", "he"],
    ["in", "id"],
    ["ji", "yi"],
    ["tl", "fil"],
    ["mo", "ro"],
    ["cmn", "zh"],
    ["sh", "sr-Latn"],
    ["en-BU", "en-MM"],
    ["iw-IL", "he-IL"],
    ["no", "no"],
    ["nn", "nn"],
    ["en-CS", "en-RS"],
    ["und-UK", "und-GB"],
  ])("applies the CLDR alias of %p as %p", (tag, canonical) => {
    expect(crGetCanonicalLocales(tag)).toEqual([canonical]);
  });

  test.each([
    ["en-u-attr-ca-gregory", "en-u-attr-ca-gregory"],
    ["en-u-attr", "en-u-attr"],
    ["en-u-zzz-aaa-zzz-ca-gregory", "en-u-aaa-zzz-ca-gregory"],
  ])("keeps, sorts and deduplicates the extension attributes of %p as %p", (tag, canonical) => {
    expect(crGetCanonicalLocales(tag)).toEqual([canonical]);
  });
});

describe("CrLocale options", () => {
  const overridden = new CrLocale("en-US", {
    calendar: "gregory",
    hourCycle: "h23",
    numeric: true,
    caseFirst: "upper",
    collation: "phonebk",
    numberingSystem: "latn",
    region: "GB",
    script: "Latn",
    language: "fr",
  });

  test("override the tag", () => {
    expect(overridden.toString()).toBe("fr-Latn-GB-u-ca-gregory-co-phonebk-hc-h23-kf-upper-kn-nu-latn");
  });

  test("set the base name", () => {
    expect(overridden.baseName).toBe("fr-Latn-GB");
  });

  test("set the subtag getters", () => {
    expect([overridden.language, overridden.script, overridden.region]).toEqual(["fr", "Latn", "GB"]);
  });

  test("set the keyword getters", () => {
    const keywords = [overridden.calendar, overridden.collation, overridden.hourCycle, overridden.caseFirst, overridden.numberingSystem];

    expect(keywords).toEqual(["gregory", "phonebk", "h23", "upper", "latn"]);
    expect(overridden.numeric).toBe(true);
  });

  test("string conversion matches toString", () => {
    expect(String(overridden)).toBe(overridden.toString());
  });

  test("keep extension attributes", () => {
    expect(new CrLocale("en-u-attr", {calendar: "buddhist"}).toString()).toBe("en-u-attr-ca-buddhist");
  });
});

describe("CrLocale numeric", () => {
  test("a bare kn keyword reads as true and stays bare", () => {
    const locale = new CrLocale("en-u-kn");

    expect(locale.numeric).toBe(true);
    expect(locale.toString()).toBe("en-u-kn");
  });

  test("kn-false reads as false", () => {
    expect(new CrLocale("en-u-kn-false").numeric).toBe(false);
  });

  test("numeric false writes kn-false", () => {
    expect(new CrLocale("en", {numeric: false}).toString()).toBe("en-u-kn-false");
  });

  test("a Locale argument keeps its keywords", () => {
    expect(new CrLocale(new CrLocale("de-u-hc-h12")).hourCycle).toBe("h12");
  });
});

describe("CrLocale likely subtags", () => {
  test.each(LIKELY_SUBTAGS)("%p maximizes to %p", (tag, maximal) => {
    expect(new CrLocale(tag).maximize().toString()).toBe(maximal);
  });

  test.each(LIKELY_SUBTAGS.map(([tag, , minimal]) => [tag, minimal]))("%p minimizes to %p", (tag, minimal) => {
    expect(new CrLocale(tag).minimize().toString()).toBe(minimal);
  });
});

describe("CrLocale errors", () => {
  test.each([
    ["no tag", undefined],
    ["a number", 5],
  ])("%s throws a TypeError", (_kind, tag) => {
    expect(() => new CrLocale(tag)).toThrow(TypeError);
  });

  test("an empty tag throws a RangeError", () => {
    expect(() => new CrLocale("")).toThrow(RangeError);
  });

  test.each([{hourCycle: "h99"}, {region: "ABC"}, {calendar: "x"}, {language: "en-US"}])("the option %j throws a RangeError", (options) => {
    expect(() => new CrLocale("en", options)).toThrow(RangeError);
  });

  test("null options throw a TypeError", () => {
    expect(() => new CrLocale("en", null)).toThrow(TypeError);
  });
});

describe("crSupportedValuesOf", () => {
  test.each([
    ["calendar", ["gregory"]],
    ["numberingSystem", ["latn"]],
    ["collation", ["phonebk", "trad", "unihan"]],
  ])("lists every %s", (key, values) => {
    expect(crSupportedValuesOf(key)).toEqual(values);
  });

  test("lists currencies sorted", () => {
    const currencies = crSupportedValuesOf("currency");

    expect(currencies).toContain("EUR");
    expect(currencies).toEqual([...currencies].sort());
  });

  test("lists the 45 sanctioned units", () => {
    const units = crSupportedValuesOf("unit");

    expect(units).toContain("kilometer");
    expect(units).toHaveLength(45);
  });

  test("lists time zones", () => {
    expect(crSupportedValuesOf("timeZone")).toContain("Europe/Amsterdam");
  });

  test("an unknown key throws a RangeError", () => {
    expect(() => crSupportedValuesOf("color")).toThrow(RangeError);
  });
});
