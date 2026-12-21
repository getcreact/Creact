import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import "../src/globals/on-demand/timezones.js";
import {patchDateLocaleMethods} from "../src/globals/intl/date-time/date-patches.js";
import {CrDateTimeFormat} from "../src/globals/intl/date-time/date-time-format.js";
import type {CrDateTimeFormatOptions} from "../src/globals/intl/date-time/types.js";

const JANUARY_FIFTH = Date.UTC(2026, 0, 5, 15, 4, 6, 789);
const GREGORIAN_LATIN = {calendar: "gregory", numberingSystem: "latn"};

describe("CrDateTimeFormat.resolvedOptions", () => {
  test("no fields default to a numeric date", () => {
    expect(new CrDateTimeFormat("en-US", {timeZone: "UTC"}).resolvedOptions()).toEqual({
      locale: "en-US",
      ...GREGORIAN_LATIN,
      timeZone: "UTC",
      year: "numeric",
      month: "numeric",
      day: "numeric",
    });
  });

  test("hour and minute resolve to the locale's pattern and a canonical zone", () => {
    expect(new CrDateTimeFormat("en-GB", {timeZone: "Asia/Kolkata", hour: "numeric", minute: "numeric"}).resolvedOptions()).toEqual({
      locale: "en-GB",
      ...GREGORIAN_LATIN,
      timeZone: "Asia/Calcutta",
      hourCycle: "h23",
      hour12: false,
      hour: "2-digit",
      minute: "2-digit",
    });
  });

  test("an hc keyword in the locale sets the hour cycle", () => {
    expect(new CrDateTimeFormat("nl-NL-u-hc-h12", {timeZone: "UTC", timeStyle: "short"}).resolvedOptions()).toEqual({
      locale: "nl-NL-u-hc-h12",
      ...GREGORIAN_LATIN,
      timeZone: "UTC",
      hourCycle: "h12",
      hour12: true,
      timeStyle: "short",
    });
  });

  test("a lowercase utc zone resolves to UTC", () => {
    expect(new CrDateTimeFormat("de", {timeZone: "utc", dateStyle: "long"}).resolvedOptions()).toEqual({
      locale: "de",
      ...GREGORIAN_LATIN,
      timeZone: "UTC",
      dateStyle: "long",
    });
  });

  test("hour12 in Japanese resolves to the h11 cycle", () => {
    expect(new CrDateTimeFormat("ja-JP", {timeZone: "UTC", hour: "numeric", hour12: true}).resolvedOptions().hourCycle).toBe("h11");
  });
});

describe("CrDateTimeFormat errors", () => {
  test("an invalid locale throws before null options are read", () => {
    expect(() => new CrDateTimeFormat("en-!!", null as unknown as CrDateTimeFormatOptions)).toThrow(RangeError);
  });

  test("an unknown zone throws a RangeError", () => {
    expect(() => new CrDateTimeFormat("en-US", {timeZone: "Mars/Olympus"})).toThrow(RangeError);
  });

  test("a style mixed with a field throws a TypeError", () => {
    expect(() => new CrDateTimeFormat("en-US", {dateStyle: "short", hour: "numeric"})).toThrow(TypeError);
  });

  test("an unknown field value throws a RangeError", () => {
    expect(() => new CrDateTimeFormat("en-US", {month: "huge" as "long"})).toThrow(RangeError);
  });

  test("formatting NaN throws a RangeError", () => {
    expect(() => new CrDateTimeFormat("en-US").format(Number.NaN)).toThrow(RangeError);
  });

  test("formatting an invalid Date throws Invalid time value", () => {
    expect(() => new CrDateTimeFormat("en-US").format(new Date(Number.NaN))).toThrow("Invalid time value");
  });
});

describe("CrDateTimeFormat statics and tags", () => {
  test("format is a bound getter", () => {
    const {format} = new CrDateTimeFormat("en-US", {timeZone: "UTC"});

    expect([JANUARY_FIFTH].map(format)).toEqual(["1/5/2026"]);
  });

  test("the string tag is Intl.DateTimeFormat", () => {
    expect(Object.prototype.toString.call(new CrDateTimeFormat())).toBe("[object Intl.DateTimeFormat]");
  });

  test("supportedLocalesOf drops unknown locales", () => {
    expect(CrDateTimeFormat.supportedLocalesOf(["nl-NL", "xx-XX", "de"])).toEqual(["nl-NL", "de"]);
  });
});

describe("Date locale methods after patchDateLocaleMethods", () => {
  const names = ["toLocaleString", "toLocaleDateString", "toLocaleTimeString"] as const;
  const saved = names.map((name) => Object.getOwnPropertyDescriptor(Date.prototype, name));

  beforeEach(() => patchDateLocaleMethods());

  afterEach(() => {
    names.forEach((name, index) => {
      const descriptor = saved[index];
      if (descriptor) Object.defineProperty(Date.prototype, name, descriptor);
    });
  });

  const cases: Array<[(typeof names)[number], string, Intl.DateTimeFormatOptions, string]> = [
    ["toLocaleString", "en-US", {}, "1/5/2026, 3:04:06 PM"],
    ["toLocaleDateString", "en-GB", {}, "05/01/2026"],
    ["toLocaleTimeString", "nl-NL", {}, "15:04:06"],
    ["toLocaleDateString", "en-US", {month: "long"}, "January"],
    ["toLocaleTimeString", "en-US", {hour: "numeric"}, "3 PM"],
    ["toLocaleString", "de-DE", {dateStyle: "short"}, "05.01.26"],
  ];

  test.each(cases)("%s in %s with %j gives %p", (name, locale, options, expected) => {
    expect(new Date(JANUARY_FIFTH)[name](locale, {...options, timeZone: "UTC"})).toBe(expected);
  });

  test("an invalid date gives Invalid Date", () => {
    expect(new Date(Number.NaN).toLocaleString()).toBe("Invalid Date");
  });

  test("toLocaleDateString rejects a timeStyle", () => {
    expect(() => new Date(JANUARY_FIFTH).toLocaleDateString("en-US", {timeStyle: "short"})).toThrow(TypeError);
  });
});
