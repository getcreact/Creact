import {describe, expect, test} from "bun:test";

import {CrListFormat, type CrListFormatStyle, type CrListFormatType} from "../src/globals/intl/list-format.js";
import {DATA_LOCALES} from "../src/globals/intl/locale/data-locales.js";
import {NODE_LIST_PATTERNS} from "./fixtures/intl-list-format-node.js";

const TYPES: readonly CrListFormatType[] = ["conjunction", "disjunction", "unit"];
const STYLES: readonly CrListFormatStyle[] = ["long", "short", "narrow"];

const NODE_ROWS = Object.entries(NODE_LIST_PATTERNS).flatMap(([locale, patterns]) =>
  TYPES.flatMap((type, typeIndex) => STYLES.map((style, styleIndex) => [locale, type, style, patterns[typeIndex * STYLES.length + styleIndex]] as const)),
);

function formatZeroToFourItems(format: CrListFormat): string[] {
  return [[], ["a"], ["a", "b"], ["a", "b", "c"], ["a", "b", "c", "d"]].map((items) => format.format(items));
}

describe("Intl.ListFormat data matches Node", () => {
  test("the Node table covers every data locale", () => {
    expect(Object.keys(NODE_LIST_PATTERNS)).toEqual([...DATA_LOCALES]);
  });

  test.each(NODE_ROWS)("%s %s %s formats 0 to 4 items like Node", (locale, type, style, patterns) => {
    const format = new CrListFormat(locale, {type, style});

    expect(formatZeroToFourItems(format)).toEqual(["", "a", ...(patterns ?? "").split("|")]);
  });
});

describe("Intl.ListFormat resolvedOptions", () => {
  test("gives the locale, type and style asked for", () => {
    expect(new CrListFormat("de-DE", {type: "unit", style: "short"}).resolvedOptions()).toEqual({locale: "de-DE", type: "unit", style: "short"});
  });

  test.each(["nl", "nl-BE"])("defaults %s to conjunction, long", (locale) => {
    expect(new CrListFormat(locale).resolvedOptions()).toEqual({locale, type: "conjunction", style: "long"});
  });

  test("lists locale, type and style in that order", () => {
    expect(Object.keys(new CrListFormat("en-US").resolvedOptions())).toEqual(["locale", "type", "style"]);
  });
});

describe("Intl.ListFormat options", () => {
  test.each([
    ["type", "x"],
    ["style", "x"],
    ["localeMatcher", "x"],
  ])("an unknown %s value is a RangeError", (name, value) => {
    expect(() => new CrListFormat("en", {[name]: value})).toThrow(RangeError);
  });

  test("an invalid locale tag is a RangeError", () => {
    expect(() => new CrListFormat("x-bad-!")).toThrow(RangeError);
  });

  test.each([null, 5, "long"])("options %p are a TypeError", (options) => {
    expect(() => new CrListFormat("en", options)).toThrow(TypeError);
  });

  test("undefined options use the defaults", () => {
    expect(new CrListFormat("en-US", undefined).format(["a", "b"])).toBe("a and b");
  });

  test("option values are converted to strings", () => {
    const type = {toString: () => "disjunction"};

    expect(new CrListFormat("en-US", {type}).format(["a", "b"])).toBe("a or b");
  });

  test("a symbol option value is a TypeError", () => {
    expect(() => new CrListFormat("en-US", {style: Symbol("x")})).toThrow(TypeError);
  });
});

describe("Intl.ListFormat object", () => {
  test("format rejects a foreign receiver", () => {
    expect(() => CrListFormat.prototype.format.call({}, [])).toThrow(TypeError);
  });

  test("resolvedOptions rejects an undefined receiver", () => {
    expect(() => CrListFormat.prototype.resolvedOptions.call(undefined)).toThrow(TypeError);
  });

  test("supportedLocalesOf drops unknown locales", () => {
    expect(CrListFormat.supportedLocalesOf(["nl-BE", "xx", "en-GB", "de"])).toEqual(["nl-BE", "en-GB", "de"]);
  });

  test("supportedLocalesOf accepts the lookup matcher", () => {
    expect(CrListFormat.supportedLocalesOf("en-US", {localeMatcher: "lookup"})).toEqual(["en-US"]);
  });

  test("supportedLocalesOf rejects null options", () => {
    expect(() => CrListFormat.supportedLocalesOf("en", null)).toThrow(TypeError);
  });

  test("supportedLocalesOf rejects an unknown matcher", () => {
    expect(() => CrListFormat.supportedLocalesOf("en", {localeMatcher: "x"})).toThrow(RangeError);
  });

  test("reports its Intl class name", () => {
    expect(Object.prototype.toString.call(new CrListFormat("en"))).toBe("[object Intl.ListFormat]");
  });

  test("has constructor length 0", () => {
    expect(CrListFormat.length).toBe(0);
  });
});
