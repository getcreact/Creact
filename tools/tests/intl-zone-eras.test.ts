import {describe, expect, test} from "bun:test";

import {ruleText} from "../generate/intl/zones/encode.ts";
import {verifyEras} from "../generate/intl/zones/era-check.ts";
import {currentEraStart, fitEras} from "../generate/intl/zones/eras.ts";
import {ruleTransitions} from "../generate/intl/zones/rules.ts";
import type {Era} from "../generate/intl/zones/types.ts";
import {HISTORY_START, HISTORY_UNTIL, historyWithOneOffYear, YEAR_ROUND_DAYLIGHT} from "./support/zone-history.ts";
import {APRIL_TO_OCTOBER, MARCH_TO_NOVEMBER} from "./support/zone-transitions.ts";

function summary(eras: readonly Era[]): [number, number, string | boolean][] {
  return eras.map((era) => [era.from, era.offset, "rule" in era ? ruleText(era.rule) : era.daylight]);
}

describe("fitEras", () => {
  test("a one-off daylight year splits the rule era around it", () => {
    const [toDaylight, toStandard] = YEAR_ROUND_DAYLIGHT;
    const eras = fitEras(historyWithOneOffYear(), -300, HISTORY_START, HISTORY_UNTIL, -300);

    expect(summary(eras)).toEqual([
      [HISTORY_START, -300, "4.0.1.3c/a.0.0.3c/1o"],
      [toDaylight?.at, -240, true],
      [toStandard?.at, -300, "4.0.1.3c/a.0.0.3c/1o"],
    ]);
  });

  test("transitions on the same dates every year fit one rule era", () => {
    const transitions = [1991, 1992, 1993].flatMap((year) => [
      {at: Date.UTC(year, 0, 1, 5), before: -300, after: -240},
      {at: Date.UTC(year, 3, 1, 4), before: -240, after: -300},
    ]);
    const eras = fitEras(transitions, -300, HISTORY_START, HISTORY_UNTIL, -300);

    expect(summary(eras)).toEqual([
      [HISTORY_START, -300, false],
      [Date.UTC(1991, 0, 1, 5), -300, "1.7.1.0/4.7.1.0/1o"],
      [Date.UTC(1993, 3, 1, 4), -300, false],
    ]);
  });

  test("a single year of daylight time stays two fixed eras", () => {
    const transitions = ruleTransitions(APRIL_TO_OCTOBER, 1992, 1992);
    const [toDaylight, toStandard] = transitions;
    const eras = fitEras(transitions, -300, HISTORY_START, HISTORY_UNTIL, -300);

    expect(summary(eras)).toEqual([
      [HISTORY_START, -300, false],
      [toDaylight?.at, -240, true],
      [toStandard?.at, -300, false],
    ]);
  });

  test("a lasting change of offset is not daylight time", () => {
    const change = {at: Date.UTC(1995, 5, 1), before: 600, after: 660};

    expect(summary(fitEras([change], 600, HISTORY_START, HISTORY_UNTIL, 660))).toEqual([
      [HISTORY_START, 600, false],
      [change.at, 660, false],
    ]);
  });

  test("the eras reproduce every transition", () => {
    const transitions = historyWithOneOffYear();
    const eras = fitEras(transitions, -300, HISTORY_START, HISTORY_UNTIL, -300);

    expect(() => verifyEras("Test/Zone", eras, transitions, -300, HISTORY_UNTIL)).not.toThrow();
  });
});

describe("currentEraStart", () => {
  test("the start is the first transition from which the current rule holds", () => {
    const actual = [...ruleTransitions(APRIL_TO_OCTOBER, 1990, 2006), ...ruleTransitions(MARCH_TO_NOVEMBER, 2007, 2010)];
    const current = ruleTransitions(MARCH_TO_NOVEMBER, 1989, 2010);

    expect(currentEraStart(actual, current)).toBe(Date.UTC(2006, 10, 5, 6));
  });

  test("a zone the current rule always described starts at its first listed transition", () => {
    const current = ruleTransitions(MARCH_TO_NOVEMBER, 1969, 2010);

    expect(currentEraStart(current.slice(2), current)).toBe(current[1]?.at);
  });

  test("no transitions at all give no start", () => {
    expect(currentEraStart([], [])).toBe(-Infinity);
  });

  test("a fixed zone starts at its last change", () => {
    const change = {at: Date.UTC(1995, 5, 1), before: 600, after: 660};

    expect(currentEraStart([change], [])).toBe(change.at);
  });
});
