import {describe, expect, test} from "bun:test";

import {fitRule, ruleTransitions, sameTransitions} from "../generate/intl/zones/rules.ts";
import type {Rule, Transition} from "../generate/intl/zones/types.ts";
import {americanTransitions, ANY_WEEKDAY, DAY, europeanTransitions, FRIDAY, lastWeekdayOf, MINUTE, nthWeekdayOf, SUNDAY, THURSDAY, yearlyTransitions} from "./support/zone-transitions.ts";

function fittedRule(transitions: readonly Transition[]): Rule {
  const rule = fitRule(transitions);
  if (rule === null) throw new Error("the transitions fit no rule");

  return rule;
}

describe("fitRule", () => {
  test("European transitions fit last-Sunday rules that replay them", () => {
    const transitions = europeanTransitions();
    const rule = fittedRule(transitions);

    expect(rule).toEqual({
      std: 60,
      dst: 120,
      toDst: {m: 3, wd: SUNDAY, day: 0, time: 120},
      toStd: {m: 10, wd: SUNDAY, day: 0, time: 180},
    });
    expect(ruleTransitions(rule, 2024, 2035)).toEqual(transitions);
  });

  test("American transitions fit nth-Sunday rules that replay them", () => {
    const transitions = americanTransitions();
    const rule = fittedRule(transitions);

    expect(rule).toEqual({
      std: -300,
      dst: -240,
      toDst: {m: 3, wd: SUNDAY, day: 8, time: 120},
      toStd: {m: 11, wd: SUNDAY, day: 1, time: 120},
    });
    expect(ruleTransitions(rule, 2024, 2035)).toEqual(transitions);
  });

  test("a southern zone that starts the year in daylight time fits a rule", () => {
    const transitions = yearlyTransitions(
      600,
      660,
      (year) => nthWeekdayOf(year, 10, SUNDAY, 1) + (120 - 600) * MINUTE,
      (year) => nthWeekdayOf(year, 4, SUNDAY, 1) + (180 - 660) * MINUTE,
    );
    const rule = fittedRule(transitions);

    expect(rule).toEqual({
      std: 600,
      dst: 660,
      toDst: {m: 10, wd: SUNDAY, day: 1, time: 120},
      toStd: {m: 4, wd: SUNDAY, day: 1, time: 180},
    });
    expect(sameTransitions(ruleTransitions(rule, 2024, 2035), transitions)).toBe(true);
  });

  test("a change at 24:00 belongs to the day before", () => {
    const transitions = yearlyTransitions(
      120,
      180,
      (year) => lastWeekdayOf(year, 4, FRIDAY) - 120 * MINUTE,
      (year) => lastWeekdayOf(year, 10, THURSDAY) + (1440 - 180) * MINUTE,
    );
    const rule = fittedRule(transitions);

    expect(rule.toDst).toEqual({m: 4, wd: FRIDAY, day: 0, time: 0});
    expect(rule.toStd).toEqual({m: 10, wd: THURSDAY, day: 0, time: 1440});
    expect(ruleTransitions(rule, 2024, 2035)).toEqual(transitions);
  });

  test("a change before midnight belongs to the day after", () => {
    const transitions = yearlyTransitions(
      0,
      60,
      (year) => nthWeekdayOf(year, 4, SUNDAY, 1) - 60 * MINUTE,
      (year) => lastWeekdayOf(year, 10, SUNDAY) + (120 - 60) * MINUTE,
    );
    const rule = fittedRule(transitions);

    expect(rule.toDst).toEqual({m: 4, wd: SUNDAY, day: 1, time: -60});
    expect(ruleTransitions(rule, 2024, 2035)).toEqual(transitions);
  });

  test("no transitions give no rule", () => {
    expect(fitRule([])).toBeNull();
  });

  test("an odd number of transitions gives no rule", () => {
    expect(fitRule(europeanTransitions().slice(1))).toBeNull();
  });

  test("more than two offsets give no rule", () => {
    const transitions = europeanTransitions().map((t, i) => (i === 5 ? {...t, before: 120, after: 90} : t));

    expect(fitRule(transitions)).toBeNull();
  });

  test("dates that follow no weekday rule give no rule", () => {
    const starts = [
      [2024, 3, 10],
      [2025, 2, 27],
      [2026, 2, 15],
      [2027, 2, 7],
      [2028, 1, 26],
      [2029, 1, 14],
    ];
    const transitions = starts.flatMap(([year = 0, month = 0, day = 0]) => [
      {at: Date.UTC(year, month - 1, day, 2), before: 60, after: 0},
      {at: Date.UTC(year, month - 1, day + 35, 2), before: 0, after: 60},
    ]);

    expect(fitRule(transitions)).toBeNull();
  });

  test("the same date every year fits an any-weekday rule", () => {
    const transitions = yearlyTransitions(
      180,
      240,
      (year) => Date.UTC(year, 3, 1) - 180 * MINUTE,
      (year) => Date.UTC(year, 9, 1) - 240 * MINUTE,
    );
    const rule = fittedRule(transitions);

    expect(rule.toDst).toEqual({m: 4, wd: ANY_WEEKDAY, day: 1, time: 0});
    expect(rule.toStd).toEqual({m: 10, wd: ANY_WEEKDAY, day: 1, time: 0});
    expect(ruleTransitions(rule, 2024, 2035)).toEqual(transitions);
  });

  test("one year that moved away from the rule gives no rule", () => {
    const transitions = europeanTransitions().map((t, i) => (i === 6 ? {...t, at: t.at + 7 * DAY} : t));

    expect(fitRule(transitions)).toBeNull();
  });
});

describe("ruleTransitions", () => {
  test("two transitions per year, in time order", () => {
    const transitions = ruleTransitions(fittedRule(europeanTransitions()), 2026, 2027);

    expect(transitions).toEqual([
      {at: Date.UTC(2026, 2, 29, 1), before: 60, after: 120},
      {at: Date.UTC(2026, 9, 25, 1), before: 120, after: 60},
      {at: Date.UTC(2027, 2, 28, 1), before: 60, after: 120},
      {at: Date.UTC(2027, 9, 31, 1), before: 120, after: 60},
    ]);
  });
});

describe("sameTransitions", () => {
  test("equal lists match", () => {
    expect(sameTransitions(europeanTransitions(), europeanTransitions())).toBe(true);
  });

  test("a list with a transition missing does not match", () => {
    const transitions = europeanTransitions();

    expect(sameTransitions(transitions, transitions.slice(1))).toBe(false);
  });

  test("a moved instant does not match", () => {
    const transitions = europeanTransitions();
    const moved = transitions.map((t, i) => (i === 3 ? {...t, at: t.at + MINUTE} : t));

    expect(sameTransitions(transitions, moved)).toBe(false);
  });

  test("a different new offset does not match", () => {
    const transitions = europeanTransitions();
    const otherOffset = transitions.map((t, i) => (i === 3 ? {...t, after: 90} : t));

    expect(sameTransitions(transitions, otherOffset)).toBe(false);
  });
});
