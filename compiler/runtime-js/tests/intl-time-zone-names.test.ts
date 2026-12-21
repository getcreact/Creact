import {describe, expect, test} from "bun:test";

import "../src/globals/on-demand/timezones.js";
import {canonicalTimeZone} from "../src/globals/intl/time-zone/names.js";
import {supportedTimeZones} from "../src/globals/intl/time-zone/table.js";
import {zoneMetazone} from "../src/globals/intl/time-zone/offsets.js";

describe("canonicalTimeZone", () => {
  test.each([
    ["Europe/Amsterdam", "Europe/Amsterdam"],
    ["europe/amsterdam", "Europe/Amsterdam"],
    ["Asia/Kolkata", "Asia/Calcutta"],
    ["asia/calcutta", "Asia/Calcutta"],
    ["Europe/Kyiv", "Europe/Kiev"],
    ["US/Pacific", "America/Los_Angeles"],
    ["US/Eastern", "America/New_York"],
    ["EST5EDT", "America/New_York"],
    ["America/Argentina/Buenos_Aires", "America/Buenos_Aires"],
  ])("the name or link %p resolves to %p like ICU", (name, canonical) => {
    expect(canonicalTimeZone(name)).toBe(canonical);
  });

  test.each(["UTC", "utc", "Etc/UTC", "etc/utc", "GMT", "Etc/GMT", "Etc/GMT0", "Etc/GMT+0", "Etc/GMT-0", "Zulu", "UCT"])("the UTC alias %p becomes UTC", (name) => {
    expect(canonicalTimeZone(name)).toBe("UTC");
  });

  test.each([
    ["Etc/GMT+5", "Etc/GMT+5"],
    ["etc/gmt-14", "Etc/GMT-14"],
    ["Etc/GMT+12", "Etc/GMT+12"],
  ])("the Etc zone %p resolves to %p", (name, canonical) => {
    expect(canonicalTimeZone(name)).toBe(canonical);
  });

  test.each([
    ["+01:00", "+01:00"],
    ["+0530", "+05:30"],
    ["-08", "-08:00"],
    ["-00:00", "+00:00"],
    ["+23:59", "+23:59"],
  ])("the offset %p normalizes to %p", (name, canonical) => {
    expect(canonicalTimeZone(name)).toBe(canonical);
  });

  test.each(["Etc/GMT+13", "Etc/GMT+05", "Etc/GMT-15", "+24:00", "+05:60", "+5"])("%p outside the Etc or offset limits gives null", (name) => {
    expect(canonicalTimeZone(name)).toBeNull();
  });

  test.each(["Mars/Olympus", "", "Factory"])("the unknown name %p gives null", (name) => {
    expect(canonicalTimeZone(name)).toBeNull();
  });
});

describe("supportedTimeZones", () => {
  const zones = supportedTimeZones();

  test("lists every canonical zone like V8", () => {
    expect(zones.length).toBe(418);
  });

  test("is sorted", () => {
    expect(zones[0]).toBe("Africa/Abidjan");
    expect([...zones].sort()).toEqual(zones);
  });

  test("uses the canonical name of a linked zone", () => {
    expect(zones).toContain("Asia/Calcutta");
    expect(zones).not.toContain("Asia/Kolkata");
  });

  test("leaves out UTC", () => {
    expect(zones).not.toContain("UTC");
  });
});

describe("zoneMetazone", () => {
  test.each([
    ["Europe/Amsterdam", "ce"],
    ["America/New_York", "ue"],
    ["europe/london", "gmt"],
  ])("the daylight zone %p is in metazone %p", (zone, metazone) => {
    expect(zoneMetazone(zone)).toBe(metazone);
  });

  test.each([
    ["Pacific/Honolulu", "hi"],
    ["America/Phoenix", "um"],
    ["Africa/Algiers", "ce"],
    ["Africa/Abidjan", "gmt"],
  ])("the zone %p without daylight time is in metazone %p", (zone, metazone) => {
    expect(zoneMetazone(zone)).toBe(metazone);
  });

  test.each([
    ["US/Eastern", "ue"],
    ["US/Hawaii", "hi"],
  ])("the alias %p resolves to metazone %p", (zone, metazone) => {
    expect(zoneMetazone(zone)).toBe(metazone);
  });

  test.each(["Asia/Calcutta", "Asia/Kolkata", "Africa/Casablanca", "UTC", "Mars/Olympus"])("%p has no metazone", (zone) => {
    expect(zoneMetazone(zone)).toBe("");
  });
});
