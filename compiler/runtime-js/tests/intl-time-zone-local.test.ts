import {afterEach, beforeEach, describe, expect, spyOn, test} from "bun:test";

import "../src/globals/on-demand/timezones.js";
import {canonicalTimeZone} from "../src/globals/intl/time-zone/names.js";
import {localTimeZone} from "../src/globals/intl/time-zone/local-zone.js";
import {zoneIsDaylight, zoneOffsetMinutes} from "../src/globals/intl/time-zone/offsets.js";

const COMMON_OFFSET_ZONES = [
  "Europe/London",
  "Europe/Berlin",
  "Europe/Bucharest",
  "Africa/Lagos",
  "Africa/Johannesburg",
  "Europe/Moscow",
  "Asia/Tehran",
  "Asia/Dubai",
  "Asia/Kabul",
  "Asia/Karachi",
  "Asia/Calcutta",
  "Asia/Katmandu",
  "Asia/Dhaka",
  "Asia/Rangoon",
  "Asia/Jakarta",
  "Asia/Shanghai",
  "Asia/Tokyo",
  "Australia/Darwin",
  "Australia/Brisbane",
  "Australia/Adelaide",
  "Australia/Sydney",
  "Pacific/Auckland",
  "Pacific/Chatham",
  "Atlantic/Cape_Verde",
  "America/Godthab",
  "America/Sao_Paulo",
  "America/Santiago",
  "America/St_Johns",
  "America/Halifax",
  "America/Caracas",
  "America/New_York",
  "America/Bogota",
  "America/Chicago",
  "America/Mexico_City",
  "America/Denver",
  "America/Phoenix",
  "America/Los_Angeles",
  "America/Anchorage",
  "Pacific/Honolulu",
];

const host = globalThis as {__cr_viewport?: unknown};

function useHostTimeZone(timeZone: string): void {
  host.__cr_viewport = {conventions: {timeZone}};
}

describe("localTimeZone", () => {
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

  test.each([
    ["Europe/Amsterdam", "Europe/Amsterdam"],
    ["Asia/Kolkata", "Asia/Calcutta"],
  ])("the host's zone %p is used as %p", (hostZone, expected) => {
    useHostTimeZone(hostZone);

    expect(localTimeZone()).toBe(expected);
  });

  test.each([
    ["UTC", "UTC"],
    ["Europe/Amsterdam", "Europe/Berlin"],
    ["Europe/London", "Europe/London"],
    ["America/New_York", "America/New_York"],
    ["America/Los_Angeles", "America/Los_Angeles"],
    ["Asia/Kolkata", "Asia/Calcutta"],
    ["Australia/Sydney", "Australia/Sydney"],
    ["Pacific/Chatham", "Pacific/Chatham"],
  ])("without a host zone the engine zone %p is guessed as %p", (engineZone, guess) => {
    useHostTimeZone("");
    process.env.TZ = engineZone;

    expect(localTimeZone()).toBe(guess);
  });

  test("an unknown host zone falls back to the guess", () => {
    useHostTimeZone("Mars/Olympus");
    process.env.TZ = "America/New_York";

    expect(localTimeZone()).toBe("America/New_York");
  });

  test("the local zone takes its offsets from the engine's Date", () => {
    useHostTimeZone("America/Mexico_City");
    process.env.TZ = "America/Mexico_City";
    const time = Date.UTC(2020, 6, 1, 12);

    expect(zoneOffsetMinutes("America/Mexico_City", time)).toBe(-new Date(time).getTimezoneOffset());
    expect(zoneOffsetMinutes("America/Mexico_City", time)).toBe(-300);
  });

  describe("a host zone the engine disagrees with", () => {
    beforeEach(() => {
      useHostTimeZone("Asia/Tokyo");
      process.env.TZ = "America/New_York";
    });

    test("is still the local zone", () => {
      expect(localTimeZone()).toBe("Asia/Tokyo");
    });

    test("takes its offset from the table", () => {
      expect(zoneOffsetMinutes("Asia/Tokyo", Date.UTC(2026, 6, 1))).toBe(540);
    });

    test("takes its daylight flag from the table", () => {
      expect(zoneIsDaylight("Asia/Tokyo", Date.UTC(2026, 6, 1))).toBe(false);
    });
  });

  test.each(COMMON_OFFSET_ZONES)("the common-offset zone %p is canonical", (zone) => {
    expect(canonicalTimeZone(zone)).toBe(zone);
  });

  test.each(COMMON_OFFSET_ZONES)("the engine zone %p is guessed as itself", (zone) => {
    useHostTimeZone("");
    process.env.TZ = zone;

    expect(localTimeZone()).toBe(zone);
  });

  test.each([
    [-405, -345, "+05:45"],
    [255, 195, "-04:15"],
  ])("engine offsets %p and %p that no zone has give the offset zone %p", (januaryOffset, julyOffset, expected) => {
    useHostTimeZone("");
    const offsets = spyOn(Date.prototype, "getTimezoneOffset");
    offsets.mockImplementation(function (this: Date) {
      return this.getUTCMonth() === 0 ? januaryOffset : julyOffset;
    });

    try {
      expect(localTimeZone()).toBe(expected);
    } finally {
      offsets.mockRestore();
    }
  });
});
