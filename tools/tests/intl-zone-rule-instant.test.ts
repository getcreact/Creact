import {describe, expect, test} from "bun:test";

import {ruleDay, ruleInstant} from "../generate/intl/zones/rule-instant.ts";
import {ANY_WEEKDAY, SUNDAY, THURSDAY} from "./support/zone-transitions.ts";

describe("ruleDay", () => {
  test("the last weekday of a month", () => {
    expect(ruleDay(2026, 3, SUNDAY, 0)).toBe(29);
    expect(ruleDay(2026, 2, 6, 0)).toBe(28);
    expect(ruleDay(2026, 2, SUNDAY, 0)).toBe(22);
    expect(ruleDay(2026, 2, 1, 0)).toBe(23);
    expect(ruleDay(2024, 2, THURSDAY, 0)).toBe(29);
  });

  test("the weekday on or after a day", () => {
    expect(ruleDay(2026, 3, SUNDAY, 8)).toBe(8);
    expect(ruleDay(2026, 11, SUNDAY, 1)).toBe(1);
    expect(ruleDay(2026, 3, 6, 2)).toBe(7);
    expect(ruleDay(2026, 3, 6, 8)).toBe(14);
    expect(ruleDay(2025, 3, SUNDAY, 8)).toBe(9);
  });

  test("any weekday keeps the day of the month", () => {
    expect(ruleDay(2026, 4, ANY_WEEKDAY, 1)).toBe(1);
    expect(ruleDay(2027, 4, ANY_WEEKDAY, 1)).toBe(1);
  });
});

describe("ruleInstant", () => {
  test("subtracts the offset before the transition from the wall time", () => {
    const lastSundayOfMarch = {m: 3, wd: SUNDAY, day: 0, time: 120};

    expect(ruleInstant(2026, lastSundayOfMarch, 60)).toBe(Date.UTC(2026, 2, 29, 1));
    expect(ruleInstant(2026, lastSundayOfMarch, -300)).toBe(Date.UTC(2026, 2, 29, 7));
  });

  test("a time past midnight or before it moves to the neighbouring day", () => {
    expect(ruleInstant(2026, {m: 3, wd: SUNDAY, day: 0, time: 1440}, 0)).toBe(Date.UTC(2026, 2, 30));
    expect(ruleInstant(2026, {m: 3, wd: SUNDAY, day: 1, time: -60}, 0)).toBe(Date.UTC(2026, 1, 28, 23));
  });
});
