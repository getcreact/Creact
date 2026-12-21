import {describe, expect, test} from "bun:test";

import {CrCollator} from "../src/globals/intl/collator.js";

function resolvedExtensions(locales: string, options?: Record<string, unknown>): unknown[] {
  const resolved = new CrCollator(locales, options).resolvedOptions();

  return [resolved.locale, resolved.collation, resolved.numeric, resolved.caseFirst];
}

function resolvedCollation(locales: string): unknown[] {
  const resolved = new CrCollator(locales).resolvedOptions();

  return [resolved.locale, resolved.collation];
}

describe("CrCollator resolvedOptions", () => {
  test("gives the defaults for a plain locale", () => {
    expect(new CrCollator("en-US").resolvedOptions()).toEqual({
      locale: "en-US",
      usage: "sort",
      sensitivity: "variant",
      ignorePunctuation: false,
      collation: "default",
      numeric: false,
      caseFirst: "false",
    });
  });

  test("lists its keys in spec order", () => {
    expect(Object.keys(new CrCollator("de").resolvedOptions())).toEqual(["locale", "usage", "sensitivity", "ignorePunctuation", "collation", "numeric", "caseFirst"]);
  });

  test("reports the locale's own caseFirst default", () => {
    expect(new CrCollator("da").resolvedOptions().caseFirst).toBe("upper");
  });

  test("reports the requested usage", () => {
    expect(new CrCollator("en", {usage: "search"}).resolvedOptions().usage).toBe("search");
  });
});

describe("CrCollator unicode extensions", () => {
  test.each([
    ["en-u-kn-true", {numeric: true}, ["en-u-kn", "default", true, "false"]],
    ["en-u-kn-false", undefined, ["en-u-kn-false", "default", false, "false"]],
    ["en-u-kn-foo", undefined, ["en", "default", false, "false"]],
    ["en-u-co-phonebk", undefined, ["en", "default", false, "false"]],
    ["de-u-co-phonebk", undefined, ["de-u-co-phonebk", "phonebk", false, "false"]],
    ["de-u-co-phonebk", {collation: "default"}, ["de", "default", false, "false"]],
    ["de-u-co-standard", undefined, ["de", "default", false, "false"]],
    ["de-u-co-search", undefined, ["de", "default", false, "false"]],
    ["es-u-co-trad", undefined, ["es-u-co-trad", "trad", false, "false"]],
    ["en", {collation: "foo"}, ["en", "default", false, "false"]],
    ["en-u-kf-upper", undefined, ["en-u-kf-upper", "default", false, "upper"]],
    ["en-US-u-ca-gregory-kn", undefined, ["en-US-u-kn", "default", true, "false"]],
    ["en-u-kn", {numeric: false}, ["en", "default", false, "false"]],
    ["en-u-kf-upper", {caseFirst: "lower"}, ["en", "default", false, "lower"]],
    ["de", {collation: "phonebk"}, ["de", "phonebk", false, "false"]],
  ] as const)("%s with %o resolves to %o", (locales, options, expected) => {
    expect(resolvedExtensions(locales, options)).toEqual([...expected]);
  });

  test.each([
    ["zh", ["zh", "unihan"]],
    ["zh-TW", ["zh-TW", "unihan"]],
    ["zh-u-co-unihan", ["zh-u-co-unihan", "unihan"]],
    ["zh-u-co-pinyin", ["zh", "unihan"]],
  ] as const)("Chinese %s reports the code point Han order it applies", (locales, expected) => {
    expect(resolvedCollation(locales)).toEqual([...expected]);
  });
});

describe("CrCollator option coercion", () => {
  test("a non-empty string numeric option is true", () => {
    expect(new CrCollator("en", {numeric: "no"}).resolvedOptions().numeric).toBe(true);
  });

  test("a zero numeric option is false", () => {
    expect(new CrCollator("en", {numeric: 0}).resolvedOptions().numeric).toBe(false);
  });

  test("a truthy ignorePunctuation option is true", () => {
    expect(new CrCollator("en", {ignorePunctuation: 1}).resolvedOptions().ignorePunctuation).toBe(true);
  });

  test("a primitive options value is ignored", () => {
    expect(new CrCollator("en", "x" as never).resolvedOptions().locale).toBe("en");
  });

  test.each([
    ["sensitivity", "Base"],
    ["caseFirst", "UPPER"],
    ["usage", "find"],
    ["localeMatcher", "x"],
    ["collation", "x"],
  ])("an unknown %s value %s is a RangeError", (name, value) => {
    expect(() => new CrCollator("en", {[name]: value})).toThrow(RangeError);
  });

  test("null options are a TypeError", () => {
    expect(() => new CrCollator("en", null)).toThrow(TypeError);
  });

  test("an invalid locale tag is a RangeError", () => {
    expect(() => new CrCollator("en_US!")).toThrow(RangeError);
  });

  test("an invalid locale throws before null options are rejected", () => {
    expect(() => new CrCollator("en-!!", null)).toThrow(RangeError);
  });

  test("an invalid locale throws before the options are read", () => {
    let read = false;
    const options = {
      get usage() {
        read = true;

        return "sort";
      },
    };

    expect(() => new CrCollator("en-!!", options)).toThrow(RangeError);
    expect(read).toBe(false);
  });
});
