import {describe, expect, test} from "bun:test";

import {CrLocale} from "../src/globals/intl/locale/intl-locale.js";
import type {CrLocaleParts} from "../src/globals/intl/locale/types.js";
import {canonicalizeLocaleList, canonicalizeParts, formatLocale} from "../src/globals/intl/locale/canonical.js";
import {parseLocale, titleCase} from "../src/globals/intl/locale/parse.js";

function parsedTag(tag: string): CrLocaleParts {
  const parts = parseLocale(tag);
  if (parts === null) throw new Error(`malformed tag: ${tag}`);

  return parts;
}

function canonicalTag(tag: string): string {
  return formatLocale(parsedTag(tag));
}

describe("parseLocale and formatLocale", () => {
  test.each([
    ["EN-us", "en-US"],
    ["zh-hant-tw", "zh-Hant-TW"],
    ["EN-US-U-HC-H23-CA-BUDDHIST", "en-US-u-ca-buddhist-hc-h23"],
    ["de-DE-1996", "de-DE-1996"],
    ["en-a-bbb-u-ca-gregory", "en-a-bbb-u-ca-gregory"],
    ["en-x-foo", "en-x-foo"],
  ])("%p round-trips as %p", (tag, canonical) => {
    expect(canonicalTag(tag)).toBe(canonical);
  });

  test.each([
    ["de-1996-1901", "de-1901-1996"],
    ["sl-rozaj-biske-1994", "sl-1994-biske-rozaj"],
  ])("the variants of %p come out sorted as %p", (tag, canonical) => {
    expect(canonicalTag(tag)).toBe(canonical);
  });

  test.each([
    ["en-u-kn-true", "en-u-kn"],
    ["en-u-ca-gregory-ca-buddhist", "en-u-ca-gregory"],
    ["en-u-hc-h23-ca-gregory", "en-u-ca-gregory-hc-h23"],
  ])("the keywords of %p drop true values and duplicates and sort as %p", (tag, canonical) => {
    expect(canonicalTag(tag)).toBe(canonical);
  });

  test.each([
    ["en-u-ca-gregory-a-foo-x-priv", "en-a-foo-u-ca-gregory-x-priv"],
    ["en-x-a-b", "en-x-a-b"],
  ])("the extensions of %p sort by singleton with private use last as %p", (tag, canonical) => {
    expect(canonicalTag(tag)).toBe(canonical);
  });

  test.each(["", "e", "zh-cmn", "en--US", "en-", "en-US-u", "en-x", "en-a", "en-a-foo-a-bar", "toolongsubtag", "de-1996-1996", "en-u-ca-gregory-u-nu-latn", "en_GB", "x-priv"])(
    "the malformed tag %p parses to null",
    (tag) => {
      expect(parseLocale(tag)).toBeNull();
    },
  );
});

describe("canonicalizeParts", () => {
  test("applies aliases", () => {
    expect(formatLocale(canonicalizeParts(parsedTag("sh-BU")))).toBe("sr-Latn-MM");
  });

  test("leaves its input untouched", () => {
    const parts = parsedTag("sh-BU");
    canonicalizeParts(parts);

    expect(formatLocale(parts)).toBe("sh-BU");
  });
});

describe("titleCase", () => {
  test.each([
    ["hANT", "Hant"],
    ["l", "L"],
  ])("%p becomes %p", (text, expected) => {
    expect(titleCase(text)).toBe(expected);
  });
});

describe("canonicalizeLocaleList", () => {
  test("deduplicates tags that differ only in case", () => {
    expect(canonicalizeLocaleList(["en-us", "EN-US", "nl"])).toEqual(["en-US", "nl"]);
  });

  test("undefined gives an empty list", () => {
    expect(canonicalizeLocaleList(undefined)).toEqual([]);
  });

  test("a number gives an empty list", () => {
    expect(canonicalizeLocaleList(5)).toEqual([]);
  });

  test("accepts a Locale object", () => {
    expect(canonicalizeLocaleList(new CrLocale("de-AT"))).toEqual(["de-AT"]);
  });

  test.each([
    ["null", null],
    ["a number entry", ["en", 5]],
    ["only a number entry", [5]],
  ])("%s throws a TypeError", (_kind, locales) => {
    expect(() => canonicalizeLocaleList(locales)).toThrow(TypeError);
  });

  test.each(["x-y-", "en_GB"])("the malformed tag %p throws a RangeError like browsers", (tag) => {
    expect(() => canonicalizeLocaleList(tag)).toThrow(RangeError);
  });
});
