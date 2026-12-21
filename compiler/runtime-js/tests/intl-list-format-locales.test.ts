import {describe, expect, test} from "bun:test";

import {CrListFormat, type CrListFormatStyle, type CrListFormatType} from "../src/globals/intl/list-format.js";

const TYPES: readonly CrListFormatType[] = ["conjunction", "disjunction", "unit"];
const STYLES: readonly CrListFormatStyle[] = ["long", "short", "narrow"];
const NAMES = ["Anna", "Bert", "Carl"];

function formatInEveryTypeAndStyle(locale: string): string[] {
  return TYPES.flatMap((type) => STYLES.map((style) => new CrListFormat(locale, {type, style}).format(NAMES)));
}

describe("Intl.ListFormat named locales", () => {
  const NAMED_LOCALES: [string, string[]][] = [
    [
      "en-US",
      [
        "Anna, Bert, and Carl",
        "Anna, Bert, & Carl",
        "Anna, Bert, Carl",
        "Anna, Bert, or Carl",
        "Anna, Bert, or Carl",
        "Anna, Bert, or Carl",
        "Anna, Bert, Carl",
        "Anna, Bert, Carl",
        "Anna Bert Carl",
      ],
    ],
    [
      "en-GB",
      [
        "Anna, Bert and Carl",
        "Anna, Bert and Carl",
        "Anna, Bert, Carl",
        "Anna, Bert or Carl",
        "Anna, Bert or Carl",
        "Anna, Bert or Carl",
        "Anna, Bert, Carl",
        "Anna, Bert, Carl",
        "Anna Bert Carl",
      ],
    ],
    [
      "nl-NL",
      [
        "Anna, Bert en Carl",
        "Anna, Bert & Carl",
        "Anna, Bert, Carl",
        "Anna, Bert of Carl",
        "Anna, Bert of Carl",
        "Anna, Bert of Carl",
        "Anna, Bert en Carl",
        "Anna, Bert, Carl",
        "Anna, Bert, Carl",
      ],
    ],
    [
      "de-DE",
      [
        "Anna, Bert und Carl",
        "Anna, Bert und Carl",
        "Anna, Bert und Carl",
        "Anna, Bert oder Carl",
        "Anna, Bert oder Carl",
        "Anna, Bert oder Carl",
        "Anna, Bert und Carl",
        "Anna, Bert und Carl",
        "Anna, Bert und Carl",
      ],
    ],
    [
      "da-DK",
      [
        "Anna, Bert og Carl",
        "Anna, Bert og Carl",
        "Anna, Bert og Carl",
        "Anna, Bert eller Carl",
        "Anna, Bert el. Carl",
        "Anna, Bert el. Carl",
        "Anna, Bert og Carl",
        "Anna, Bert og Carl",
        "Anna, Bert og Carl",
      ],
    ],
    [
      "es-ES",
      [
        "Anna, Bert y Carl",
        "Anna, Bert y Carl",
        "Anna, Bert y Carl",
        "Anna, Bert o Carl",
        "Anna, Bert o Carl",
        "Anna, Bert o Carl",
        "Anna, Bert y Carl",
        "Anna, Bert, Carl",
        "Anna Bert Carl",
      ],
    ],
    [
      "ja-JP",
      [
        "Anna、Bert、Carl",
        "Anna、Bert、Carl",
        "Anna、Bert、Carl",
        "Anna、Bert、またはCarl",
        "Anna、Bert、またはCarl",
        "Anna、Bert、またはCarl",
        "Anna Bert Carl",
        "Anna Bert Carl",
        "AnnaBertCarl",
      ],
    ],
    ["zh-CN", ["Anna、Bert和Carl", "Anna、Bert和Carl", "Anna、Bert、Carl", "Anna、Bert或Carl", "Anna、Bert或Carl", "Anna、Bert或Carl", "AnnaBertCarl", "AnnaBertCarl", "AnnaBertCarl"]],
  ];

  test.each(NAMED_LOCALES)("%s formats three names in every type and style", (locale, expected) => {
    expect(formatInEveryTypeAndStyle(locale)).toEqual(expected);
  });

  test("en-US defaults to conjunction, long", () => {
    expect(new CrListFormat("en-US").format(["a", "b", "c"])).toBe("a, b, and c");
  });

  test("ru-RU defaults to conjunction, long", () => {
    expect(new CrListFormat("ru-RU").format(["a", "b"])).toBe("a и b");
  });

  test("Polish joins four items with commas and i", () => {
    expect(new CrListFormat("pl-PL").format(["a", "b", "c", "d"])).toBe("a, b, c i d");
  });

  test.each([
    ["nl-BE", "conjunction", "long", "a, b en c"],
    ["en-IN", "conjunction", "narrow", "a, b, and c"],
    ["en-AU", "unit", "narrow", "a b c"],
    ["es-US", "unit", "short", "a, b y c"],
    ["es-MX", "unit", "short", "a, b, c"],
  ] as const)("region variant %s inherits %s %s from its language", (locale, type, style, expected) => {
    expect(new CrListFormat(locale, {type, style}).format(["a", "b", "c"])).toBe(expected);
  });
});
