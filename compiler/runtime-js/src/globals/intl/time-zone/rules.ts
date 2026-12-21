import {MINUTE} from "./decode.js";
import type {CrExplicitOffsets, CrYearTransitions, CrZoneRule, CrZoneTransition} from "./types.js";

const DAY = 86400000;
const LAST_WEEKDAY = 0;
const ANY_WEEKDAY = 7;

let yearMemo: CrYearTransitions | null = null;

function utcMidnight(year: number, monthIndex: number, day: number): number {
  const date = new Date(0);
  date.setUTCFullYear(year, monthIndex, day);

  return date.getTime();
}

function weekdayOf(midnight: number): number {
  return (((midnight / DAY + 4) % 7) + 7) % 7;
}

function lastWeekdayOfMonth(year: number, transition: CrZoneTransition): number {
  const lastDay = utcMidnight(year, transition.month, 0);

  return lastDay - ((weekdayOf(lastDay) - transition.weekday + 7) % 7) * DAY;
}

function firstWeekdayOnOrAfter(year: number, transition: CrZoneTransition): number {
  const from = utcMidnight(year, transition.month - 1, transition.day);
  if (transition.weekday === ANY_WEEKDAY) return from;

  return from + ((transition.weekday - weekdayOf(from) + 7) % 7) * DAY;
}

function transitionDay(year: number, transition: CrZoneTransition): number {
  if (transition.day === LAST_WEEKDAY) return lastWeekdayOfMonth(year, transition);

  return firstWeekdayOnOrAfter(year, transition);
}

function transitionInstant(year: number, transition: CrZoneTransition, offsetBefore: number): number {
  return transitionDay(year, transition) + (transition.time - offsetBefore) * MINUTE;
}

function memoizedYear(standardOffset: number, rule: CrZoneRule, utcMs: number): CrYearTransitions | null {
  const memo = yearMemo;
  if (memo?.rule !== rule || memo.standardOffset !== standardOffset) return null;

  return utcMs >= memo.yearStart && utcMs < memo.yearEnd ? memo : null;
}

function yearTransitions(standardOffset: number, rule: CrZoneRule, utcMs: number): CrYearTransitions {
  const memo = memoizedYear(standardOffset, rule, utcMs);
  if (memo) return memo;

  const year = new Date(utcMs).getUTCFullYear();
  yearMemo = {
    standardOffset,
    rule,
    yearStart: utcMidnight(year, 0, 1),
    yearEnd: utcMidnight(year + 1, 0, 1),
    toDst: transitionInstant(year, rule.toDst, standardOffset),
    toStd: transitionInstant(year, rule.toStd, standardOffset + rule.delta),
  };

  return yearMemo;
}

export function ruleIsDaylight(standardOffset: number, rule: CrZoneRule, utcMs: number): boolean {
  const {toDst, toStd} = yearTransitions(standardOffset, rule, utcMs);

  return toDst < toStd ? utcMs >= toDst && utcMs < toStd : utcMs < toStd || utcMs >= toDst;
}

export function ruleOffset(standardOffset: number, rule: CrZoneRule, utcMs: number): number {
  return standardOffset + (ruleIsDaylight(standardOffset, rule, utcMs) ? rule.delta : 0);
}

export function explicitOffset(explicit: CrExplicitOffsets, utcMs: number): number {
  let low = 0;
  let high = explicit.instants.length;
  while (low < high) {
    const middle = (low + high) >> 1;
    if ((explicit.instants[middle] ?? Number.POSITIVE_INFINITY) <= utcMs) low = middle + 1;
    else high = middle;
  }

  return low === 0 ? explicit.first : (explicit.offsets[low - 1] ?? explicit.first);
}
