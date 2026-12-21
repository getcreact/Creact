import {describe, expect, test} from "bun:test";

import {CrRelativeTimeFormat} from "../src/globals/intl/relative-time-format.js";

type CrRelativeTimeInit = NonNullable<ConstructorParameters<typeof CrRelativeTimeFormat>[1]>;

const UNITS = ["year", "quarter", "month", "week", "day", "hour", "minute", "second"] as const;
const VALUES = [-2, -1, 0, 1, 2, 5];

const EXPECTED: Record<string, Record<"auto" | "always", string[][]>> = {
  "en-US": {
    auto: [
      ["2 years ago", "last year", "this year", "next year", "in 2 years", "in 5 years"],
      ["2 quarters ago", "last quarter", "this quarter", "next quarter", "in 2 quarters", "in 5 quarters"],
      ["2 months ago", "last month", "this month", "next month", "in 2 months", "in 5 months"],
      ["2 weeks ago", "last week", "this week", "next week", "in 2 weeks", "in 5 weeks"],
      ["2 days ago", "yesterday", "today", "tomorrow", "in 2 days", "in 5 days"],
      ["2 hours ago", "1 hour ago", "this hour", "in 1 hour", "in 2 hours", "in 5 hours"],
      ["2 minutes ago", "1 minute ago", "this minute", "in 1 minute", "in 2 minutes", "in 5 minutes"],
      ["2 seconds ago", "1 second ago", "now", "in 1 second", "in 2 seconds", "in 5 seconds"],
    ],
    always: [
      ["2 years ago", "1 year ago", "in 0 years", "in 1 year", "in 2 years", "in 5 years"],
      ["2 quarters ago", "1 quarter ago", "in 0 quarters", "in 1 quarter", "in 2 quarters", "in 5 quarters"],
      ["2 months ago", "1 month ago", "in 0 months", "in 1 month", "in 2 months", "in 5 months"],
      ["2 weeks ago", "1 week ago", "in 0 weeks", "in 1 week", "in 2 weeks", "in 5 weeks"],
      ["2 days ago", "1 day ago", "in 0 days", "in 1 day", "in 2 days", "in 5 days"],
      ["2 hours ago", "1 hour ago", "in 0 hours", "in 1 hour", "in 2 hours", "in 5 hours"],
      ["2 minutes ago", "1 minute ago", "in 0 minutes", "in 1 minute", "in 2 minutes", "in 5 minutes"],
      ["2 seconds ago", "1 second ago", "in 0 seconds", "in 1 second", "in 2 seconds", "in 5 seconds"],
    ],
  },
  "nl-NL": {
    auto: [
      ["2 jaar geleden", "vorig jaar", "dit jaar", "volgend jaar", "over 2 jaar", "over 5 jaar"],
      ["2 kwartalen geleden", "vorig kwartaal", "dit kwartaal", "volgend kwartaal", "over 2 kwartalen", "over 5 kwartalen"],
      ["2 maanden geleden", "vorige maand", "deze maand", "volgende maand", "over 2 maanden", "over 5 maanden"],
      ["2 weken geleden", "vorige week", "deze week", "volgende week", "over 2 weken", "over 5 weken"],
      ["eergisteren", "gisteren", "vandaag", "morgen", "overmorgen", "over 5 dagen"],
      ["2 uur geleden", "1 uur geleden", "binnen een uur", "over 1 uur", "over 2 uur", "over 5 uur"],
      ["2 minuten geleden", "1 minuut geleden", "binnen een minuut", "over 1 minuut", "over 2 minuten", "over 5 minuten"],
      ["2 seconden geleden", "1 seconde geleden", "nu", "over 1 seconde", "over 2 seconden", "over 5 seconden"],
    ],
    always: [
      ["2 jaar geleden", "1 jaar geleden", "over 0 jaar", "over 1 jaar", "over 2 jaar", "over 5 jaar"],
      ["2 kwartalen geleden", "1 kwartaal geleden", "over 0 kwartalen", "over 1 kwartaal", "over 2 kwartalen", "over 5 kwartalen"],
      ["2 maanden geleden", "1 maand geleden", "over 0 maanden", "over 1 maand", "over 2 maanden", "over 5 maanden"],
      ["2 weken geleden", "1 week geleden", "over 0 weken", "over 1 week", "over 2 weken", "over 5 weken"],
      ["2 dagen geleden", "1 dag geleden", "over 0 dagen", "over 1 dag", "over 2 dagen", "over 5 dagen"],
      ["2 uur geleden", "1 uur geleden", "over 0 uur", "over 1 uur", "over 2 uur", "over 5 uur"],
      ["2 minuten geleden", "1 minuut geleden", "over 0 minuten", "over 1 minuut", "over 2 minuten", "over 5 minuten"],
      ["2 seconden geleden", "1 seconde geleden", "over 0 seconden", "over 1 seconde", "over 2 seconden", "over 5 seconden"],
    ],
  },
  "de-DE": {
    auto: [
      ["vor 2 Jahren", "letztes Jahr", "dieses Jahr", "nächstes Jahr", "in 2 Jahren", "in 5 Jahren"],
      ["vor 2 Quartalen", "letztes Quartal", "dieses Quartal", "nächstes Quartal", "in 2 Quartalen", "in 5 Quartalen"],
      ["vor 2 Monaten", "letzten Monat", "diesen Monat", "nächsten Monat", "in 2 Monaten", "in 5 Monaten"],
      ["vor 2 Wochen", "letzte Woche", "diese Woche", "nächste Woche", "in 2 Wochen", "in 5 Wochen"],
      ["vorgestern", "gestern", "heute", "morgen", "übermorgen", "in 5 Tagen"],
      ["vor 2 Stunden", "vor 1 Stunde", "in dieser Stunde", "in 1 Stunde", "in 2 Stunden", "in 5 Stunden"],
      ["vor 2 Minuten", "vor 1 Minute", "in dieser Minute", "in 1 Minute", "in 2 Minuten", "in 5 Minuten"],
      ["vor 2 Sekunden", "vor 1 Sekunde", "jetzt", "in 1 Sekunde", "in 2 Sekunden", "in 5 Sekunden"],
    ],
    always: [
      ["vor 2 Jahren", "vor 1 Jahr", "in 0 Jahren", "in 1 Jahr", "in 2 Jahren", "in 5 Jahren"],
      ["vor 2 Quartalen", "vor 1 Quartal", "in 0 Quartalen", "in 1 Quartal", "in 2 Quartalen", "in 5 Quartalen"],
      ["vor 2 Monaten", "vor 1 Monat", "in 0 Monaten", "in 1 Monat", "in 2 Monaten", "in 5 Monaten"],
      ["vor 2 Wochen", "vor 1 Woche", "in 0 Wochen", "in 1 Woche", "in 2 Wochen", "in 5 Wochen"],
      ["vor 2 Tagen", "vor 1 Tag", "in 0 Tagen", "in 1 Tag", "in 2 Tagen", "in 5 Tagen"],
      ["vor 2 Stunden", "vor 1 Stunde", "in 0 Stunden", "in 1 Stunde", "in 2 Stunden", "in 5 Stunden"],
      ["vor 2 Minuten", "vor 1 Minute", "in 0 Minuten", "in 1 Minute", "in 2 Minuten", "in 5 Minuten"],
      ["vor 2 Sekunden", "vor 1 Sekunde", "in 0 Sekunden", "in 1 Sekunde", "in 2 Sekunden", "in 5 Sekunden"],
    ],
  },
};

const UNIT_CASES = Object.entries(EXPECTED).flatMap(([locale, byNumeric]) => (["auto", "always"] as const).map((numeric) => ({locale, numeric, expected: byNumeric[numeric]})));

describe("CrRelativeTimeFormat units", () => {
  test.each(UNIT_CASES)("$locale numeric: $numeric", ({locale, numeric, expected}) => {
    const format = new CrRelativeTimeFormat(locale, {numeric});

    expect(UNITS.map((unit) => VALUES.map((value) => format.format(value, unit)))).toEqual(expected);
  });
});

describe("CrRelativeTimeFormat styles and values", () => {
  test.each([
    ["en-US", {style: "short"}, -3, "hours", "3 hr. ago"],
    ["en-US", {style: "narrow"}, -3, "hours", "3h ago"],
    ["en-US", {style: "narrow"}, 2, "quarters", "in 2q"],
    ["nl-NL", {style: "short"}, 1.5, "days", "over 1,5 dgn"],
    ["de-DE", {style: "narrow"}, -1, "months", "vor 1\u00a0Monat"],
    ["en-US", {}, -0, "day", "0 days ago"],
    ["en-US", {numeric: "auto"}, -0, "day", "today"],
    ["en-US", {}, 1234567.891, "seconds", "in 1,234,567.891 seconds"],
  ] as Array<[string, CrRelativeTimeInit, number, string, string]>)("%s %j formats %p %s as %p", (locale, options, value, unit, expected) => {
    expect(new CrRelativeTimeFormat(locale, options).format(value, unit)).toBe(expected);
  });
});

describe("CrRelativeTimeFormat.formatToParts", () => {
  test("splits the number and keeps the unit on numeric parts", () => {
    expect(new CrRelativeTimeFormat("en-US").formatToParts(-1234.5, "days")).toEqual([
      {type: "integer", value: "1", unit: "day"},
      {type: "group", value: ",", unit: "day"},
      {type: "integer", value: "234", unit: "day"},
      {type: "decimal", value: ".", unit: "day"},
      {type: "fraction", value: "5", unit: "day"},
      {type: "literal", value: " days ago"},
    ]);
  });

  test("a named day is one literal part", () => {
    expect(new CrRelativeTimeFormat("de-DE", {numeric: "auto"}).formatToParts(-1, "day")).toEqual([{type: "literal", value: "gestern"}]);
  });
});

describe("CrRelativeTimeFormat options and statics", () => {
  test("resolvedOptions reports the style, numeric and numbering system", () => {
    expect(new CrRelativeTimeFormat("nl", {style: "short", numeric: "auto"}).resolvedOptions()).toEqual({
      locale: "nl",
      style: "short",
      numeric: "auto",
      numberingSystem: "latn",
    });
  });

  test("supportedLocalesOf drops unknown locales", () => {
    expect(CrRelativeTimeFormat.supportedLocalesOf(["de-AT", "xx"])).toEqual(["de-AT"]);
  });

  test("the string tag is Intl.RelativeTimeFormat", () => {
    expect(Object.prototype.toString.call(new CrRelativeTimeFormat())).toBe("[object Intl.RelativeTimeFormat]");
  });
});

describe("CrRelativeTimeFormat errors", () => {
  test("an unknown unit throws a RangeError", () => {
    expect(() => new CrRelativeTimeFormat("en-US").format(1, "decade")).toThrow(RangeError);
  });

  test.each([Number.NaN, Number.POSITIVE_INFINITY])("the value %p throws a RangeError", (value) => {
    expect(() => new CrRelativeTimeFormat("en-US").format(value, "day")).toThrow(RangeError);
  });

  test("an unknown style throws a RangeError", () => {
    expect(() => new CrRelativeTimeFormat("en-US", {style: "tiny" as "long"})).toThrow(RangeError);
  });

  test("rejects a bad locale before it reads the options", () => {
    expect(() => new CrRelativeTimeFormat("en-!!", null as unknown as undefined)).toThrow(RangeError);
  });
});
