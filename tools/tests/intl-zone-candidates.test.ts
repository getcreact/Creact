import {describe, expect, test} from "bun:test";

import candidates from "../generate/intl/zones/candidates.ts";
import {ruleInstant} from "../generate/intl/zones/rule-instant.ts";
import {ANY_WEEKDAY, SUNDAY} from "./support/zone-transitions.ts";

describe("candidates", () => {
  test("a day in the last week offers the last weekday first", () => {
    const list = candidates(Date.UTC(2026, 2, 29, 1), 60);

    expect(list[0]).toEqual({m: 3, wd: SUNDAY, day: 0, time: 120});
    expect(list.slice(1, 8).map((c) => c.day)).toEqual([23, 24, 25, 26, 27, 28, 29]);
  });

  test("a day in the second week offers day 8 before the other start days", () => {
    const list = candidates(Date.UTC(2026, 2, 8, 7), -300);

    expect(list[0]).toEqual({m: 3, wd: SUNDAY, day: 8, time: 120});
    expect(list.slice(1, 7).map((c) => c.day)).toEqual([2, 3, 4, 5, 6, 7]);
    expect(list.some((c) => c.day === 0)).toBe(false);
  });

  test("the day before and the day after carry the same wall time", () => {
    const list = candidates(Date.UTC(2026, 2, 8, 7), -300);

    expect(list).toContainEqual({m: 3, wd: 6, day: 1, time: 120 + 1440});
    expect(list).toContainEqual({m: 3, wd: 1, day: 8, time: 120 - 1440});
  });

  test("the fixed dates come after every weekday rule", () => {
    const list = candidates(Date.UTC(2026, 2, 8, 7), -300);

    expect(list.slice(-3)).toEqual([
      {m: 3, wd: ANY_WEEKDAY, day: 8, time: 120},
      {m: 3, wd: ANY_WEEKDAY, day: 7, time: 120 + 1440},
      {m: 3, wd: ANY_WEEKDAY, day: 9, time: 120 - 1440},
    ]);
    expect(list.slice(0, -3).some((c) => c.wd === ANY_WEEKDAY)).toBe(false);
  });

  test("every candidate reproduces the instant it was made from", () => {
    const at = Date.UTC(2026, 9, 31, 21);

    for (const candidate of candidates(at, 180)) {
      expect(ruleInstant(2026, candidate, 180)).toBe(at);
    }
  });
});
