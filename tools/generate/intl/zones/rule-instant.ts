import {MINUTE} from "./time.ts";
import type {RuleTransition} from "./types.ts";

export const LAST_WEEKDAY = 0;
export const ANY_WEEKDAY = 7;

export function daysInMonth(year: number, month: number): number {
  return new Date(Date.UTC(year, month, 0)).getUTCDate();
}

function weekdayOf(year: number, month: number, day: number): number {
  return new Date(Date.UTC(year, month - 1, day)).getUTCDay();
}

function lastWeekdayOfMonth(year: number, month: number, weekday: number): number {
  const last = daysInMonth(year, month);

  return last - ((weekdayOf(year, month, last) - weekday + 7) % 7);
}

function firstWeekdayOnOrAfter(year: number, month: number, weekday: number, day: number): number {
  return day + ((weekday - weekdayOf(year, month, day) + 7) % 7);
}

export function ruleDay(year: number, month: number, weekday: number, day: number): number {
  if (weekday === ANY_WEEKDAY) return day;

  return day === LAST_WEEKDAY ? lastWeekdayOfMonth(year, month, weekday) : firstWeekdayOnOrAfter(year, month, weekday, day);
}

export function ruleInstant(year: number, transition: RuleTransition, before: number): number {
  return Date.UTC(year, transition.m - 1, ruleDay(year, transition.m, transition.wd, transition.day)) + (transition.time - before) * MINUTE;
}
