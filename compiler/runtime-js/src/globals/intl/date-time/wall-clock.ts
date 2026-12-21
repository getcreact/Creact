import {zoneOffsetMinutes} from "../time-zone/offsets.js";
import type {CrDateFormatter, CrInstant, CrWallClock} from "./types.js";

const SECOND = 1000;
const MINUTE = 60 * SECOND;
const HOUR = 60 * MINUTE;
const DAY = 24 * HOUR;
const MAX_TIME = 8.64e15;
const DAYS_FROM_YEAR_ZERO_MARCH = 719468;
const DAYS_PER_CYCLE = 146097;

function civilDate(days: number): {year: number; month: number; day: number} {
  const shifted = days + DAYS_FROM_YEAR_ZERO_MARCH;
  const cycle = Math.floor(shifted / DAYS_PER_CYCLE);
  const dayOfCycle = shifted - cycle * DAYS_PER_CYCLE;
  const yearOfCycle = Math.floor((dayOfCycle - Math.floor(dayOfCycle / 1460) + Math.floor(dayOfCycle / 36524) - Math.floor(dayOfCycle / 146096)) / 365);
  const dayOfYear = dayOfCycle - (365 * yearOfCycle + Math.floor(yearOfCycle / 4) - Math.floor(yearOfCycle / 100));
  const monthFromMarch = Math.floor((5 * dayOfYear + 2) / 153);
  const day = dayOfYear - Math.floor((153 * monthFromMarch + 2) / 5) + 1;
  const month = monthFromMarch < 10 ? monthFromMarch + 3 : monthFromMarch - 9;

  return {year: yearOfCycle + cycle * 400 + (month <= 2 ? 1 : 0), month, day};
}

function wallClock(localMs: number): CrWallClock {
  const days = Math.floor(localMs / DAY);
  const timeOfDay = localMs - days * DAY;

  return {
    ...civilDate(days),
    weekday: (((days + 4) % 7) + 7) % 7,
    hour: Math.floor(timeOfDay / HOUR),
    minute: Math.floor((timeOfDay % HOUR) / MINUTE),
    second: Math.floor((timeOfDay % MINUTE) / SECOND),
    millisecond: timeOfDay % SECOND,
  };
}

export function toTimeValue(date: unknown): number {
  const time = date === undefined ? Date.now() : Number(date);
  if (!Number.isFinite(time) || Math.abs(time) > MAX_TIME) throw new RangeError("Invalid time value");

  return Math.trunc(time) + 0;
}

export function instantOf(formatter: CrDateFormatter, utcMs: number): CrInstant {
  const offset = zoneOffsetMinutes(formatter.timeZone, utcMs);

  return {utcMs, offset, wallClock: wallClock(utcMs + offset * MINUTE)};
}
