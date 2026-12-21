import {ANY_WEEKDAY, daysInMonth, LAST_WEEKDAY} from "./rule-instant.ts";
import {DAY, MINUTE} from "./time.ts";
import type {RuleTransition} from "./types.ts";

interface WallClockReading {
  readonly date: Date;
  readonly time: number;
}

const WEEK_STARTS = [1, 8, 15, 22];

function isInLastWeek(date: Date): boolean {
  return date.getUTCDate() + 7 > daysInMonth(date.getUTCFullYear(), date.getUTCMonth() + 1);
}

function weekStartsReaching(dayOfMonth: number): number[] {
  return WEEK_STARTS.filter((start) => dayOfMonth >= start && dayOfMonth < start + 7);
}

function otherStartsReaching(dayOfMonth: number): number[] {
  const starts: number[] = [];
  for (let start = Math.max(1, dayOfMonth - 6); start <= dayOfMonth; start++) {
    if (!WEEK_STARTS.includes(start)) starts.push(start);
  }

  return starts;
}

function ruleDaysReaching(date: Date): number[] {
  const dayOfMonth = date.getUTCDate();

  return [...(isInLastWeek(date) ? [LAST_WEEKDAY] : []), ...weekStartsReaching(dayOfMonth), ...otherStartsReaching(dayOfMonth)];
}

function wallClockReadings(at: number, before: number): WallClockReading[] {
  const local = at + before * MINUTE;
  const midnight = Math.floor(local / DAY) * DAY;

  return [0, -1, 1].map((shift) => ({
    date: new Date(midnight + shift * DAY),
    time: (local - midnight) / MINUTE - shift * 1440,
  }));
}

function weekdayRules({date, time}: WallClockReading): RuleTransition[] {
  return ruleDaysReaching(date).map((day) => ({m: date.getUTCMonth() + 1, wd: date.getUTCDay(), day, time}));
}

function fixedDateRule({date, time}: WallClockReading): RuleTransition {
  return {m: date.getUTCMonth() + 1, wd: ANY_WEEKDAY, day: date.getUTCDate(), time};
}

export default function candidates(at: number, before: number): RuleTransition[] {
  const readings = wallClockReadings(at, before);

  return [...readings.flatMap(weekdayRules), ...readings.map(fixedDateRule)];
}
