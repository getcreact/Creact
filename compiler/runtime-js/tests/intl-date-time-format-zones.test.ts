import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import "../src/globals/on-demand/timezones.js";
import {CrDateTimeFormat} from "../src/globals/intl/date-time/date-time-format.js";
import type {CrDateTimeFormatOptions} from "../src/globals/intl/date-time/types.js";

type CrZoneCase = [string, number, string];

const SHORT_DATE_LONG_TIME: CrDateTimeFormatOptions = {dateStyle: "short", timeStyle: "long"};
const HOUR_MINUTE_OFFSET: CrDateTimeFormatOptions = {hour: "numeric", minute: "numeric", timeZoneName: "shortOffset"};

const DST_CASES: CrZoneCase[] = [
  ["Europe/Amsterdam", Date.UTC(2026, 2, 29, 0, 59), "3/29/26, 1:59:00 AM GMT+1"],
  ["Europe/Amsterdam", Date.UTC(2026, 2, 29, 1, 0), "3/29/26, 3:00:00 AM GMT+2"],
  ["Europe/Amsterdam", Date.UTC(2026, 9, 25, 0, 59), "10/25/26, 2:59:00 AM GMT+2"],
  ["Europe/Amsterdam", Date.UTC(2026, 9, 25, 1, 0), "10/25/26, 2:00:00 AM GMT+1"],
  ["America/New_York", Date.UTC(2026, 2, 8, 6, 59), "3/8/26, 1:59:00 AM EST"],
  ["America/New_York", Date.UTC(2026, 2, 8, 7, 0), "3/8/26, 3:00:00 AM EDT"],
  ["America/New_York", Date.UTC(2026, 10, 1, 5, 59), "11/1/26, 1:59:00 AM EDT"],
  ["America/New_York", Date.UTC(2026, 10, 1, 6, 0), "11/1/26, 1:00:00 AM EST"],
  ["Australia/Sydney", Date.UTC(2026, 3, 4, 15, 59), "4/5/26, 2:59:00 AM GMT+11"],
  ["Australia/Sydney", Date.UTC(2026, 3, 4, 16, 0), "4/5/26, 2:00:00 AM GMT+10"],
  ["Australia/Sydney", Date.UTC(2026, 9, 3, 15, 59), "10/4/26, 1:59:00 AM GMT+10"],
  ["Australia/Sydney", Date.UTC(2026, 9, 3, 16, 0), "10/4/26, 3:00:00 AM GMT+11"],
  ["Asia/Kolkata", Date.UTC(2026, 5, 1, 12, 0), "6/1/26, 5:30:00 PM GMT+5:30"],
  ["Pacific/Chatham", Date.UTC(2026, 3, 4, 13, 59), "4/5/26, 3:44:00 AM GMT+13:45"],
  ["Pacific/Chatham", Date.UTC(2026, 3, 4, 14, 0), "4/5/26, 2:45:00 AM GMT+12:45"],
  ["Pacific/Chatham", Date.UTC(2026, 8, 26, 13, 59), "9/27/26, 2:44:00 AM GMT+12:45"],
  ["Pacific/Chatham", Date.UTC(2026, 8, 26, 14, 0), "9/27/26, 3:45:00 AM GMT+13:45"],
];

const DST_OFFSET_CASES: CrZoneCase[] = [
  ["Europe/Amsterdam", Date.UTC(2026, 2, 29, 0, 59), "01:59 GMT+1"],
  ["Europe/Amsterdam", Date.UTC(2026, 2, 29, 1, 0), "03:00 GMT+2"],
  ["Europe/Amsterdam", Date.UTC(2026, 9, 25, 0, 59), "02:59 GMT+2"],
  ["Europe/Amsterdam", Date.UTC(2026, 9, 25, 1, 0), "02:00 GMT+1"],
  ["America/New_York", Date.UTC(2026, 2, 8, 6, 59), "01:59 GMT-5"],
  ["America/New_York", Date.UTC(2026, 2, 8, 7, 0), "03:00 GMT-4"],
  ["America/New_York", Date.UTC(2026, 10, 1, 5, 59), "01:59 GMT-4"],
  ["America/New_York", Date.UTC(2026, 10, 1, 6, 0), "01:00 GMT-5"],
  ["Australia/Sydney", Date.UTC(2026, 3, 4, 15, 59), "02:59 GMT+11"],
  ["Australia/Sydney", Date.UTC(2026, 3, 4, 16, 0), "02:00 GMT+10"],
  ["Australia/Sydney", Date.UTC(2026, 9, 3, 15, 59), "01:59 GMT+10"],
  ["Australia/Sydney", Date.UTC(2026, 9, 3, 16, 0), "03:00 GMT+11"],
  ["Asia/Kolkata", Date.UTC(2026, 5, 1, 12, 0), "17:30 GMT+5:30"],
  ["Pacific/Chatham", Date.UTC(2026, 3, 4, 13, 59), "03:44 GMT+13:45"],
  ["Pacific/Chatham", Date.UTC(2026, 3, 4, 14, 0), "02:45 GMT+12:45"],
  ["Pacific/Chatham", Date.UTC(2026, 8, 26, 13, 59), "02:44 GMT+12:45"],
  ["Pacific/Chatham", Date.UTC(2026, 8, 26, 14, 0), "03:45 GMT+13:45"],
];

const EARLIER_YEAR_CASES: CrZoneCase[] = [
  ["America/New_York", Date.UTC(2005, 2, 20, 12), "3/20/05, 7:00:00 AM EST"],
  ["America/New_York", Date.UTC(1974, 0, 10, 12), "1/10/74, 8:00:00 AM EDT"],
  ["Europe/Moscow", Date.UTC(2012, 0, 15, 12), "1/15/12, 4:00:00 PM GMT+4"],
  ["Asia/Tehran", Date.UTC(2020, 5, 1, 12), "6/1/20, 4:30:00 PM GMT+4:30"],
];

const GENERIC_NAME_CASES: Array<[string, string, "longGeneric" | "shortGeneric", string]> = [
  ["en-US", "America/Los_Angeles", "longGeneric", "Pacific Time"],
  ["en-US", "America/Los_Angeles", "shortGeneric", "PT"],
  ["en-US", "America/Phoenix", "longGeneric", "Mountain Standard Time"],
  ["en-US", "America/Phoenix", "shortGeneric", "MST"],
  ["en-US", "Pacific/Honolulu", "shortGeneric", "HST"],
  ["en-GB", "Europe/Paris", "shortGeneric", "CET"],
  ["en-GB", "Europe/Paris", "longGeneric", "Central European Time"],
  ["de-DE", "Europe/Berlin", "shortGeneric", "MEZ"],
  ["en-US", "UTC", "longGeneric", "GMT"],
  ["fr-FR", "UTC", "shortGeneric", "UTC"],
];

function formatted(locale: string, options: CrDateTimeFormatOptions, time: number): string {
  return new CrDateTimeFormat(locale, options).format(time);
}

function timeZoneNameOf(locale: string, timeZone: string, timeZoneName: "longGeneric" | "shortGeneric"): string | undefined {
  const parts = new CrDateTimeFormat(locale, {timeZone, timeZoneName}).formatToParts(Date.UTC(2026, 6, 1, 12));

  return parts.find((part) => part.type === "timeZoneName")?.value;
}

describe("CrDateTimeFormat named zones across DST transitions", () => {
  test.each(DST_CASES)("en-US %s at %p formats as %p", (timeZone, time, expected) => {
    expect(formatted("en-US", {...SHORT_DATE_LONG_TIME, timeZone}, time)).toBe(expected);
  });

  test.each(DST_OFFSET_CASES)("en-GB %s at %p shows the offset %p", (timeZone, time, expected) => {
    expect(formatted("en-GB", {...HOUR_MINUTE_OFFSET, timeZone}, time)).toBe(expected);
  });
});

describe("CrDateTimeFormat named zones in earlier years", () => {
  test.each(EARLIER_YEAR_CASES)("%s at %p formats as %p", (timeZone, time, expected) => {
    expect(formatted("en-US", {...SHORT_DATE_LONG_TIME, timeZone}, time)).toBe(expected);
  });
});

describe("CrDateTimeFormat generic zone names", () => {
  test.each(GENERIC_NAME_CASES)("%s %s %s is %p", (locale, timeZone, style, expected) => {
    expect(timeZoneNameOf(locale, timeZone, style)).toBe(expected);
  });
});

describe("CrDateTimeFormat default time zone", () => {
  const host = globalThis as {__cr_viewport?: unknown};
  let savedViewport: unknown;
  let savedTimeZone: string | undefined;

  beforeEach(() => {
    savedViewport = host.__cr_viewport;
    savedTimeZone = process.env.TZ;
  });

  afterEach(() => {
    host.__cr_viewport = savedViewport;
    process.env.TZ = savedTimeZone ?? "UTC";
  });

  test("is the host's zone", () => {
    host.__cr_viewport = {conventions: {timeZone: "Europe/Amsterdam", locale: "nl-NL"}};

    expect(new CrDateTimeFormat().resolvedOptions().timeZone).toBe("Europe/Amsterdam");
  });

  test("the default locale is the host's locale", () => {
    host.__cr_viewport = {conventions: {timeZone: "Europe/Amsterdam", locale: "nl-NL"}};

    expect(new CrDateTimeFormat().resolvedOptions().locale).toBe("nl-NL");
  });

  test("the host's zone is canonicalised", () => {
    host.__cr_viewport = {conventions: {timeZone: "asia/kolkata"}};

    expect(new CrDateTimeFormat().resolvedOptions().timeZone).toBe("Asia/Calcutta");
  });

  test.each(["America/New_York", "UTC"])("without a host zone the engine zone %p is guessed", (zone) => {
    host.__cr_viewport = {conventions: {}};
    process.env.TZ = zone;

    expect(new CrDateTimeFormat().resolvedOptions().timeZone).toBe(zone);
  });

  test("the local zone formats with the engine's offsets", () => {
    host.__cr_viewport = {conventions: {timeZone: "Europe/Amsterdam"}};
    process.env.TZ = "Europe/Amsterdam";

    expect(new CrDateTimeFormat("en-GB", {timeStyle: "short"}).format(Date.UTC(2026, 6, 1, 12))).toBe("14:00");
  });
});
