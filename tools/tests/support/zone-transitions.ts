import type {Rule, Transition} from "../../generate/intl/zones/types.ts";

export const MINUTE = 60000;
export const DAY = 86400000;
export const SUNDAY = 0;
export const THURSDAY = 4;
export const FRIDAY = 5;
export const ANY_WEEKDAY = 7;

const YEARS = [2024, 2025, 2026, 2027, 2028, 2029, 2030, 2031, 2032, 2033, 2034, 2035];

export const APRIL_TO_OCTOBER: Rule = {
  std: -300,
  dst: -240,
  toDst: {m: 4, wd: SUNDAY, day: 1, time: 120},
  toStd: {m: 10, wd: SUNDAY, day: 0, time: 120},
};

export const MARCH_TO_NOVEMBER: Rule = {
  ...APRIL_TO_OCTOBER,
  toDst: {m: 3, wd: SUNDAY, day: 8, time: 120},
  toStd: {m: 11, wd: SUNDAY, day: 1, time: 120},
};

export function lastWeekdayOf(year: number, month: number, weekday: number): number {
  const date = new Date(Date.UTC(year, month, 0));
  while (date.getUTCDay() !== weekday) date.setUTCDate(date.getUTCDate() - 1);

  return date.getTime();
}

export function nthWeekdayOf(year: number, month: number, weekday: number, nth: number): number {
  const date = new Date(Date.UTC(year, month - 1, 1));
  while (date.getUTCDay() !== weekday) date.setUTCDate(date.getUTCDate() + 1);

  return date.getTime() + (nth - 1) * 7 * DAY;
}

export function yearlyTransitions(std: number, dst: number, toDstAt: (year: number) => number, toStdAt: (year: number) => number): Transition[] {
  return YEARS.flatMap((year) => [
    {at: toDstAt(year), before: std, after: dst},
    {at: toStdAt(year), before: dst, after: std},
  ]).sort((a, b) => a.at - b.at);
}

export function europeanTransitions(): Transition[] {
  return yearlyTransitions(
    60,
    120,
    (year) => lastWeekdayOf(year, 3, SUNDAY) + 60 * MINUTE,
    (year) => lastWeekdayOf(year, 10, SUNDAY) + 60 * MINUTE,
  );
}

export function americanTransitions(): Transition[] {
  return yearlyTransitions(
    -300,
    -240,
    (year) => nthWeekdayOf(year, 3, SUNDAY, 2) + (120 + 300) * MINUTE,
    (year) => nthWeekdayOf(year, 11, SUNDAY, 1) + (120 + 240) * MINUTE,
  );
}
