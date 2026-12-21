import {ruleTransitions} from "../../generate/intl/zones/rules.ts";
import type {Transition} from "../../generate/intl/zones/types.ts";
import {APRIL_TO_OCTOBER} from "./zone-transitions.ts";

export const HISTORY_START = Date.UTC(1990, 0, 1);
export const HISTORY_UNTIL = Date.UTC(1999, 0, 1);

export const YEAR_ROUND_DAYLIGHT: readonly Transition[] = [
  {at: Date.UTC(1994, 0, 6, 7), before: -300, after: -240},
  {at: Date.UTC(1994, 9, 30, 6), before: -240, after: -300},
];

export function historyWithOneOffYear(): Transition[] {
  return [...ruleTransitions(APRIL_TO_OCTOBER, 1990, 1993), ...YEAR_ROUND_DAYLIGHT, ...ruleTransitions(APRIL_TO_OCTOBER, 1995, 1998)];
}
