import {describe, expect, test} from "bun:test";

import "../src/globals/on-demand/timezones.js";
import {CrDateTimeFormat} from "../src/globals/intl/date-time/date-time-format.js";
import type {CrDateTimeFormatOptions} from "../src/globals/intl/date-time/types.js";

const JANUARY_FIFTH = Date.UTC(2026, 0, 5, 15, 4, 6, 789);

const STYLE_CASES: Array<[string, CrDateTimeFormatOptions, string]> = [
  ["en-US", {}, "1/5/2026"],
  ["en-US", {dateStyle: "full"}, "Monday, January 5, 2026"],
  ["en-US", {timeStyle: "full"}, "3:04:06 PM Coordinated Universal Time"],
  ["en-US", {dateStyle: "long"}, "January 5, 2026"],
  ["en-US", {timeStyle: "long"}, "3:04:06 PM UTC"],
  ["en-US", {dateStyle: "medium"}, "Jan 5, 2026"],
  ["en-US", {timeStyle: "medium"}, "3:04:06 PM"],
  ["en-US", {dateStyle: "short"}, "1/5/26"],
  ["en-US", {timeStyle: "short"}, "3:04 PM"],
  ["en-US", {dateStyle: "medium", timeStyle: "short"}, "Jan 5, 2026, 3:04 PM"],
  ["en-US", {dateStyle: "full", timeStyle: "short"}, "Monday, January 5, 2026 at 3:04 PM"],
  ["en-GB", {}, "05/01/2026"],
  ["en-GB", {dateStyle: "full"}, "Monday, 5 January 2026"],
  ["en-GB", {timeStyle: "full"}, "15:04:06 Coordinated Universal Time"],
  ["en-GB", {dateStyle: "long"}, "5 January 2026"],
  ["en-GB", {timeStyle: "long"}, "15:04:06 UTC"],
  ["en-GB", {dateStyle: "medium"}, "5 Jan 2026"],
  ["en-GB", {timeStyle: "medium"}, "15:04:06"],
  ["en-GB", {dateStyle: "short"}, "05/01/2026"],
  ["en-GB", {timeStyle: "short"}, "15:04"],
  ["en-GB", {dateStyle: "medium", timeStyle: "short"}, "5 Jan 2026, 15:04"],
  ["nl-NL", {}, "5-1-2026"],
  ["nl-NL", {dateStyle: "full"}, "maandag 5 januari 2026"],
  ["nl-NL", {timeStyle: "full"}, "15:04:06 gecoördineerde wereldtijd"],
  ["nl-NL", {dateStyle: "long"}, "5 januari 2026"],
  ["nl-NL", {timeStyle: "long"}, "15:04:06 UTC"],
  ["nl-NL", {dateStyle: "medium"}, "5 jan 2026"],
  ["nl-NL", {timeStyle: "medium"}, "15:04:06"],
  ["nl-NL", {dateStyle: "short"}, "05-01-2026"],
  ["nl-NL", {timeStyle: "short"}, "15:04"],
  ["nl-NL", {dateStyle: "medium", timeStyle: "short"}, "5 jan 2026, 15:04"],
  ["de-DE", {}, "5.1.2026"],
  ["de-DE", {dateStyle: "full"}, "Montag, 5. Januar 2026"],
  ["de-DE", {timeStyle: "full"}, "15:04:06 Koordinierte Weltzeit"],
  ["de-DE", {dateStyle: "medium"}, "05.01.2026"],
  ["de-DE", {dateStyle: "short"}, "05.01.26"],
  ["de-DE", {dateStyle: "medium", timeStyle: "short"}, "05.01.2026, 15:04"],
];

const FIELD_CASES: Array<[string, CrDateTimeFormatOptions, string]> = [
  ["en-US", {weekday: "long", month: "long", day: "numeric"}, "Monday, January 5"],
  ["en-US", {month: "short", day: "numeric"}, "Jan 5"],
  ["en-US", {hour: "numeric", minute: "2-digit"}, "4:04 PM"],
  ["en-US", {hour: "numeric", minute: "2-digit", hour12: true}, "4:04 PM"],
  ["en-US", {hour: "numeric", minute: "2-digit", hour12: false}, "16:04"],
  ["en-US", {hour: "2-digit", minute: "2-digit"}, "04:04 PM"],
  ["en-US", {year: "2-digit", month: "2-digit", day: "2-digit"}, "01/05/26"],
  ["en-US", {year: "numeric", month: "long"}, "January 2026"],
  ["en-US", {weekday: "short", hour: "numeric", minute: "2-digit"}, "Mon 4:04 PM"],
  ["en-US", {month: "short", day: "numeric", year: "numeric", hour: "numeric", minute: "2-digit"}, "Jan 5, 2026, 4:04 PM"],
  ["en-US", {weekday: "long"}, "Monday"],
  ["en-US", {hour: "numeric", minute: "2-digit", timeZoneName: "short"}, "4:04 PM GMT+1"],
  ["en-US", {hour: "numeric", minute: "2-digit", timeZoneName: "long"}, "4:04 PM Central European Standard Time"],
  ["en-US", {hour: "numeric", minute: "2-digit", timeZoneName: "shortOffset"}, "4:04 PM GMT+1"],
  ["en-US", {hour: "numeric", minute: "2-digit", timeZoneName: "longOffset"}, "4:04 PM GMT+01:00"],
  ["en-GB", {weekday: "long", month: "long", day: "numeric"}, "Monday 5 January"],
  ["en-GB", {month: "short", day: "numeric"}, "5 Jan"],
  ["en-GB", {hour: "numeric", minute: "2-digit"}, "16:04"],
  ["en-GB", {hour: "numeric", minute: "2-digit", hour12: true}, "4:04 pm"],
  ["en-GB", {year: "2-digit", month: "2-digit", day: "2-digit"}, "05/01/26"],
  ["en-GB", {weekday: "short", hour: "numeric", minute: "2-digit"}, "Mon 16:04"],
  ["en-GB", {hour: "numeric", minute: "2-digit", timeZoneName: "short"}, "16:04 CET"],
  ["en-GB", {hour: "numeric", minute: "2-digit", timeZoneName: "long"}, "16:04 Central European Standard Time"],
  ["nl-NL", {weekday: "long", month: "long", day: "numeric"}, "maandag 5 januari"],
  ["nl-NL", {month: "short", day: "numeric"}, "5 jan"],
  ["nl-NL", {hour: "numeric", minute: "2-digit"}, "16:04"],
  ["nl-NL", {hour: "numeric", minute: "2-digit", hour12: true}, "4:04 p.m."],
  ["nl-NL", {year: "2-digit", month: "2-digit", day: "2-digit"}, "05-01-26"],
  ["nl-NL", {year: "numeric", month: "long"}, "januari 2026"],
  ["nl-NL", {weekday: "short", hour: "numeric", minute: "2-digit"}, "ma 16:04"],
  ["nl-NL", {hour: "numeric", minute: "2-digit", timeZoneName: "short"}, "16:04 CET"],
  ["nl-NL", {hour: "numeric", minute: "2-digit", timeZoneName: "long"}, "16:04 Midden-Europese standaardtijd"],
  ["nl-NL", {hour: "numeric", minute: "2-digit", timeZoneName: "longOffset"}, "16:04 GMT+01:00"],
];

function formatted(locale: string, options: CrDateTimeFormatOptions): string {
  return new CrDateTimeFormat(locale, options).format(JANUARY_FIFTH);
}

describe("CrDateTimeFormat defaults and date and time styles in UTC", () => {
  test.each(STYLE_CASES)("%s %j formats as %p", (locale, options, expected) => {
    expect(formatted(locale, {...options, timeZone: "UTC"})).toBe(expected);
  });
});

describe("CrDateTimeFormat field options in Europe/Amsterdam", () => {
  test.each(FIELD_CASES)("%s %j formats as %p", (locale, options, expected) => {
    expect(formatted(locale, {...options, timeZone: "Europe/Amsterdam"})).toBe(expected);
  });
});
