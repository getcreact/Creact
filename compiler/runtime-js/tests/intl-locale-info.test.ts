import {describe, expect, test} from "bun:test";

import {CrLocale} from "../src/globals/intl/locale/intl-locale.js";

describe("CrLocale info", () => {
  test.each([
    ["en-US", ["h12"]],
    ["nl", ["h23"]],
    ["ko", ["h12"]],
    ["de-u-hc-h12", ["h12"]],
    ["en-CA", ["h12"]],
    ["fr-CA", ["h23"]],
    ["en-001", ["h12"]],
    ["de-001", ["h23"]],
    ["es-419", ["h12"]],
  ])("%p prefers the hour cycles %p", (tag, cycles) => {
    expect(new CrLocale(tag).getHourCycles()).toEqual(cycles);
  });

  test.each([
    ["en-US", {firstDay: 7, weekend: [6, 7]}],
    ["nl-NL", {firstDay: 1, weekend: [6, 7]}],
    ["en-IN", {firstDay: 7, weekend: [7]}],
    ["sw", {firstDay: 1, weekend: [6, 7]}],
    ["ar-SA", {firstDay: 7, weekend: [5, 6]}],
    ["fa", {firstDay: 6, weekend: [5]}],
  ])("%p has the week info %j", (tag, weekInfo) => {
    expect(new CrLocale(tag).getWeekInfo()).toEqual(weekInfo);
  });

  test.each([
    ["en-US", "ltr"],
    ["ar", "rtl"],
    ["he", "rtl"],
    ["fa", "rtl"],
    ["ae", "rtl"],
    ["nqo", "rtl"],
  ] as const)("%p is written %p", (tag, direction) => {
    expect(new CrLocale(tag).getTextInfo()).toEqual({direction});
  });

  test("the calendar is gregorian", () => {
    expect(new CrLocale("en-US").getCalendars()).toEqual(["gregory"]);
  });

  test("the numbering system is latin", () => {
    expect(new CrLocale("en-US").getNumberingSystems()).toEqual(["latn"]);
  });

  test("German lists the phonebook collation", () => {
    expect(new CrLocale("de").getCollations()).toEqual(["phonebk"]);
  });
});
