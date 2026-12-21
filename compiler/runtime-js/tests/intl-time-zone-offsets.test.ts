import {describe, expect, test} from "bun:test";

import "../src/globals/on-demand/timezones.js";
import {zoneIsDaylight, zoneOffsetMinutes} from "../src/globals/intl/time-zone/offsets.js";

type CrOffsetCase = [string, number, number];

const CURRENT_RULE_CASES: CrOffsetCase[] = [
  ["UTC", Date.UTC(2026, 0, 1), 0],
  ["Etc/GMT+5", Date.UTC(2026, 0, 1), -300],
  ["Etc/GMT-14", Date.UTC(2026, 0, 1), 840],
  ["+05:30", Date.UTC(2026, 0, 1), 330],
  ["-03:30", Date.UTC(2026, 0, 1), -210],
  ["Europe/Amsterdam", Date.UTC(2026, 2, 29, 0, 59), 60],
  ["Europe/Amsterdam", Date.UTC(2026, 2, 29, 1, 0), 120],
  ["Europe/Amsterdam", Date.UTC(2026, 9, 25, 0, 59), 120],
  ["Europe/Amsterdam", Date.UTC(2026, 9, 25, 1, 0), 60],
  ["America/New_York", Date.UTC(2026, 2, 8, 6, 59), -300],
  ["America/New_York", Date.UTC(2026, 2, 8, 7, 0), -240],
  ["America/New_York", Date.UTC(2026, 10, 1, 5, 59), -240],
  ["America/New_York", Date.UTC(2026, 10, 1, 6, 0), -300],
  ["Australia/Sydney", Date.UTC(2026, 3, 4, 15, 59), 660],
  ["Australia/Sydney", Date.UTC(2026, 3, 4, 16, 0), 600],
  ["Australia/Sydney", Date.UTC(2026, 9, 3, 15, 59), 600],
  ["Australia/Sydney", Date.UTC(2026, 9, 3, 16, 0), 660],
  ["Asia/Calcutta", Date.UTC(2026, 5, 1), 330],
  ["Pacific/Chatham", Date.UTC(2026, 3, 4, 13, 59), 825],
  ["Pacific/Chatham", Date.UTC(2026, 3, 4, 14, 0), 765],
  ["Pacific/Chatham", Date.UTC(2026, 8, 26, 13, 59), 765],
  ["Pacific/Chatham", Date.UTC(2026, 8, 26, 14, 0), 825],
  ["America/Santiago", Date.UTC(2026, 0, 15), -180],
  ["America/Santiago", Date.UTC(2026, 6, 15), -240],
  ["Africa/Casablanca", Date.UTC(2026, 0, 15), 60],
  ["Africa/Casablanca", Date.UTC(2026, 1, 20), 0],
  ["Asia/Gaza", Date.UTC(2026, 6, 1), 180],
  ["Europe/Amsterdam", Date.UTC(2035, 2, 25, 0, 59), 60],
  ["Europe/Amsterdam", Date.UTC(2035, 2, 25, 1, 0), 120],
  ["America/New_York", Date.UTC(2035, 2, 11, 7, 0), -240],
  ["Africa/Cairo", Date.UTC(2026, 3, 23, 21, 59), 120],
  ["Africa/Cairo", Date.UTC(2026, 3, 23, 22, 0), 180],
  ["Africa/Cairo", Date.UTC(2026, 9, 29, 20, 59), 180],
  ["Africa/Cairo", Date.UTC(2026, 9, 29, 21, 0), 120],
  ["Australia/Lord_Howe", Date.UTC(2026, 3, 4, 14, 59), 660],
  ["Australia/Lord_Howe", Date.UTC(2026, 3, 4, 15, 0), 630],
  ["Australia/Lord_Howe", Date.UTC(2026, 9, 3, 15, 29), 630],
  ["Australia/Lord_Howe", Date.UTC(2026, 9, 3, 15, 30), 660],
  ["America/Godthab", Date.UTC(2026, 2, 29, 0, 59), -120],
  ["America/Godthab", Date.UTC(2026, 2, 29, 1, 0), -60],
  ["America/Godthab", Date.UTC(2026, 9, 25, 0, 59), -60],
  ["America/Godthab", Date.UTC(2026, 9, 25, 1, 0), -120],
  ["Africa/Casablanca", Date.UTC(2019, 7, 1), 60],
  ["Africa/Casablanca", Date.UTC(2041, 5, 1), 60],
  ["Australia/Sydney", Date.UTC(2026, 11, 31, 23, 59), 660],
  ["Australia/Sydney", Date.UTC(2027, 0, 1), 660],
  ["europe/amsterdam", Date.UTC(2026, 6, 1), 120],
  ["Asia/Kolkata", Date.UTC(2026, 6, 1), 330],
  ["Mars/Olympus", Date.UTC(2026, 6, 1), 0],
];

const EARLIER_RULE_CASES: CrOffsetCase[] = [
  ["America/New_York", Date.UTC(2005, 2, 20, 12), -300],
  ["America/New_York", Date.UTC(2005, 3, 3, 6, 59), -300],
  ["America/New_York", Date.UTC(2005, 3, 3, 7), -240],
  ["America/New_York", Date.UTC(2005, 9, 30, 5, 59), -240],
  ["America/New_York", Date.UTC(2005, 9, 30, 6), -300],
  ["America/New_York", Date.UTC(2006, 9, 29, 5, 59), -240],
  ["America/New_York", Date.UTC(2006, 9, 29, 6), -300],
  ["America/New_York", Date.UTC(2006, 10, 5, 5, 59), -300],
  ["America/New_York", Date.UTC(1974, 0, 10), -240],
  ["America/New_York", Date.UTC(1974, 11, 1), -300],
  ["America/New_York", Date.UTC(1970, 6, 1), -240],
  ["America/New_York", Date.UTC(1969, 6, 1), -240],
  ["Europe/London", Date.UTC(1970, 0, 15), 60],
  ["Europe/London", Date.UTC(1972, 0, 15), 0],
  ["Europe/Amsterdam", Date.UTC(1975, 6, 1), 60],
  ["Europe/Amsterdam", Date.UTC(1977, 6, 1), 120],
  ["Australia/Sydney", Date.UTC(2007, 2, 28), 600],
  ["Europe/Moscow", Date.UTC(2012, 0, 15), 240],
  ["America/Sao_Paulo", Date.UTC(2017, 0, 15), -120],
  ["Pacific/Kiritimati", Date.UTC(1994, 5, 1), -600],
  ["Pacific/Apia", Date.UTC(2011, 5, 1), -660],
  ["Asia/Tehran", Date.UTC(2020, 5, 1), 270],
  ["Asia/Tehran", Date.UTC(2023, 5, 1), 210],
  ["America/Lima", Date.UTC(1986, 1, 1), -240],
  ["America/Lima", Date.UTC(1988, 1, 1), -300],
  ["Asia/Kolkata", Date.UTC(1970, 0, 1), 330],
  ["Africa/Casablanca", Date.UTC(2019, 5, 1), 0],
  ["Asia/Baghdad", Date.UTC(2000, 2, 31, 23, 59), 180],
  ["Asia/Baghdad", Date.UTC(2000, 3, 1), 240],
  ["Asia/Baghdad", Date.UTC(2003, 8, 30, 23, 59), 240],
  ["Asia/Baghdad", Date.UTC(2003, 9, 1), 180],
];

const JULY = Date.UTC(2026, 6, 1);
const JANUARY = Date.UTC(2026, 0, 1);

function noonInAprilOfYear50(day: number): number {
  return new Date(43200000).setUTCFullYear(50, 3, day);
}

describe("zoneOffsetMinutes under the current rules", () => {
  test.each(CURRENT_RULE_CASES)("%s at %p is %p minutes", (zone, time, offset) => {
    expect(zoneOffsetMinutes(zone, time)).toBe(offset);
  });

  test.each([
    ["Europe/Amsterdam", 60],
    ["Australia/Sydney", 600],
  ])("an invalid instant in %s gives the standard offset %p", (zone, offset) => {
    expect(zoneOffsetMinutes(zone, Number.NaN)).toBe(offset);
  });

  test("switching between zones and years keeps the transitions of each", () => {
    const nextWinter = Date.UTC(2027, 0, 15);
    const sequence: Array<[string, number]> = [
      ["Europe/Amsterdam", JULY],
      ["Australia/Sydney", JULY],
      ["Europe/Amsterdam", JULY],
      ["Europe/Amsterdam", nextWinter],
      ["Australia/Sydney", nextWinter],
      ["Europe/Amsterdam", Date.UTC(2027, 6, 1)],
      ["Europe/Amsterdam", JULY],
    ];

    expect(sequence.map(([zone, time]) => zoneOffsetMinutes(zone, time))).toEqual([120, 600, 120, 60, 660, 120, 120]);
  });

  test("a transition date in a year before 100 falls on the right weekday", () => {
    expect(new Date(noonInAprilOfYear50(24)).getUTCDay()).toBe(0);
    expect(zoneOffsetMinutes("America/New_York", noonInAprilOfYear50(23))).toBe(-300);
    expect(zoneOffsetMinutes("America/New_York", noonInAprilOfYear50(25))).toBe(-240);
  });
});

describe("zoneOffsetMinutes before the current rule", () => {
  test.each(EARLIER_RULE_CASES)("%s at %p is %p minutes", (zone, time, offset) => {
    expect(zoneOffsetMinutes(zone, time)).toBe(offset);
  });
});

describe("zoneIsDaylight", () => {
  test.each([
    ["Europe/Amsterdam", JULY, true],
    ["Europe/Amsterdam", JANUARY, false],
    ["Australia/Sydney", JANUARY, true],
    ["Asia/Calcutta", JULY, false],
    ["America/New_York", Date.UTC(1974, 0, 10), true],
    ["America/New_York", Date.UTC(1974, 11, 1), false],
    ["America/New_York", Date.UTC(2005, 6, 1), true],
    ["Europe/London", Date.UTC(1970, 0, 15), false],
  ] as const)("%s at %p is %p", (zone, time, daylight) => {
    expect(zoneIsDaylight(zone, time)).toBe(daylight);
  });

  test.each(["UTC", "+05:30", "Etc/GMT+5", "Mars/Olympus", "Pacific/Honolulu", "Africa/Abidjan", "Africa/Casablanca"])("%s has no daylight time", (zone) => {
    expect(zoneIsDaylight(zone, JULY)).toBe(false);
  });

  test("an invalid instant is not daylight time", () => {
    expect(zoneIsDaylight("Australia/Sydney", Number.NaN)).toBe(false);
  });
});
