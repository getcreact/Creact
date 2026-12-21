import {describe, expect, test} from "bun:test";

import "../src/globals/on-demand/timezones.js";
import {CrDateTimeFormat} from "../src/globals/intl/date-time/date-time-format.js";
import type {CrDateTimeFormatOptions} from "../src/globals/intl/date-time/types.js";

const JANUARY_FIFTH = Date.UTC(2026, 0, 5, 15, 4, 6, 789);
const HOUR = 3600000;
const DAY = 24 * HOUR;

function utcHourMinute(locale: string): CrDateTimeFormat {
  return new CrDateTimeFormat(locale, {timeZone: "UTC", hour: "numeric", minute: "2-digit"});
}

function utcYear(year: number, month = 0, day = 1): number {
  return new Date(0).setUTCFullYear(year, month, day);
}

describe("CrDateTimeFormat.formatToParts", () => {
  test("uses the spec part types", () => {
    const format = new CrDateTimeFormat("en-US", {
      timeZone: "UTC",
      weekday: "short",
      year: "numeric",
      month: "short",
      day: "numeric",
      hour: "numeric",
      minute: "2-digit",
      second: "2-digit",
      fractionalSecondDigits: 2,
      timeZoneName: "short",
    });

    expect(format.formatToParts(JANUARY_FIFTH)).toEqual([
      {type: "weekday", value: "Mon"},
      {type: "literal", value: ", "},
      {type: "month", value: "Jan"},
      {type: "literal", value: " "},
      {type: "day", value: "5"},
      {type: "literal", value: ", "},
      {type: "year", value: "2026"},
      {type: "literal", value: ", "},
      {type: "hour", value: "3"},
      {type: "literal", value: ":"},
      {type: "minute", value: "04"},
      {type: "literal", value: ":"},
      {type: "second", value: "06"},
      {type: "literal", value: "."},
      {type: "fractionalSecond", value: "78"},
      {type: "literal", value: " "},
      {type: "dayPeriod", value: "PM"},
      {type: "literal", value: " "},
      {type: "timeZoneName", value: "UTC"},
    ]);
  });

  test("joins dateStyle and timeStyle with the locale's glue", () => {
    const format = new CrDateTimeFormat("nl-NL", {timeZone: "Europe/Amsterdam", dateStyle: "full", timeStyle: "short"});

    expect(format.formatToParts(JANUARY_FIFTH)).toEqual([
      {type: "weekday", value: "maandag"},
      {type: "literal", value: " "},
      {type: "day", value: "5"},
      {type: "literal", value: " "},
      {type: "month", value: "januari"},
      {type: "literal", value: " "},
      {type: "year", value: "2026"},
      {type: "literal", value: " om "},
      {type: "hour", value: "16"},
      {type: "literal", value: ":"},
      {type: "minute", value: "04"},
    ]);
  });
});

describe("CrDateTimeFormat.formatRange", () => {
  test("times on the same day share the day period", () => {
    expect(utcHourMinute("en-US").formatRange(JANUARY_FIFTH, JANUARY_FIFTH + 2 * HOUR)).toBe("3:04\u2009–\u20095:04 PM");
  });

  test("times on different days fall back to full dates", () => {
    expect(utcHourMinute("en-US").formatRange(JANUARY_FIFTH, JANUARY_FIFTH + 2 * DAY)).toBe("1/5/2026, 3:04 PM\u2009–\u20091/7/2026, 3:04 PM");
  });

  test("equal ends format once", () => {
    expect(utcHourMinute("en-US").formatRange(JANUARY_FIFTH, JANUARY_FIFTH)).toBe("3:04 PM");
  });

  test("date and time styles keep the shared date once", () => {
    const format = new CrDateTimeFormat("en-GB", {timeZone: "UTC", dateStyle: "medium", timeStyle: "short"});

    expect(format.formatRange(JANUARY_FIFTH, JANUARY_FIFTH + HOUR)).toBe("5 Jan 2026, 15:04–16:04");
  });

  test("a 24-hour locale joins the times with an en dash", () => {
    expect(utcHourMinute("nl-NL").formatRange(JANUARY_FIFTH, JANUARY_FIFTH + HOUR)).toBe("15:04–16:04");
  });

  test("a missing end throws a TypeError", () => {
    expect(() => utcHourMinute("en-US").formatRange(JANUARY_FIFTH, undefined)).toThrow(TypeError);
  });

  test("formatRangeToParts tags each part with its range source", () => {
    expect(utcHourMinute("en-US").formatRangeToParts(JANUARY_FIFTH, JANUARY_FIFTH + 2 * HOUR)).toEqual([
      {type: "hour", value: "3", source: "startRange"},
      {type: "literal", value: ":", source: "startRange"},
      {type: "minute", value: "04", source: "startRange"},
      {type: "literal", value: "\u2009–\u2009", source: "shared"},
      {type: "hour", value: "5", source: "endRange"},
      {type: "literal", value: ":", source: "endRange"},
      {type: "minute", value: "04", source: "endRange"},
      {type: "literal", value: " ", source: "shared"},
      {type: "dayPeriod", value: "PM", source: "shared"},
    ]);
  });
});

describe("CrDateTimeFormat years outside 1 to 9999", () => {
  const cases: Array<[number, CrDateTimeFormatOptions, string]> = [
    [utcYear(-1), {year: "numeric", era: "short"}, "2 BC"],
    [utcYear(-1), {}, "1/1/2"],
    [utcYear(-1), {year: "2-digit"}, "02"],
    [utcYear(12345, 5, 7), {}, "6/7/12345"],
    [utcYear(12345, 5, 7), {year: "2-digit", month: "short"}, "Jun 45"],
    [utcYear(0), {year: "numeric", month: "short", day: "numeric", era: "long"}, "Jan 1, 1 Before Christ"],
  ];

  test.each(cases)("%p with %j formats as %p", (time, options, expected) => {
    expect(new CrDateTimeFormat("en-US", {...options, timeZone: "UTC"}).format(time)).toBe(expected);
  });
});
