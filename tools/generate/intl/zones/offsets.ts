import {DAY, MINUTE} from "./time.ts";
import type {Transition} from "./types.ts";

const WALL_CLOCK_FIELDS = ["year", "month", "day", "hour", "minute"];

const formatters = new Map<string, Intl.DateTimeFormat>();

function formatterFor(zone: string): Intl.DateTimeFormat {
  const cached = formatters.get(zone);
  if (cached) return cached;

  const formatter = new Intl.DateTimeFormat("en-US", {
    timeZone: zone,
    hourCycle: "h23",
    year: "numeric",
    month: "numeric",
    day: "numeric",
    hour: "numeric",
    minute: "numeric",
  });
  formatters.set(zone, formatter);

  return formatter;
}

function wallClockParts(zone: string, at: number): Record<string, number> {
  const fields: Record<string, number> = {};
  for (const part of formatterFor(zone).formatToParts(at)) fields[part.type] = Number(part.value);
  if (WALL_CLOCK_FIELDS.some((type) => !Number.isInteger(fields[type]))) throw new Error(`gen-zones: cannot read wall time for ${zone}`);

  return fields;
}

export function zoneOffset(zone: string, ms: number): number {
  const at = Math.floor(ms / MINUTE) * MINUTE;
  const {year = 0, month = 0, day = 0, hour = 0, minute = 0} = wallClockParts(zone, at);
  const local = Date.UTC(year, month - 1, day, hour % 24, minute);

  return Math.round((local - at) / MINUTE);
}

function firstMinuteWithNewOffset(zone: string, from: number, to: number, offset: number): number {
  let same = from / MINUTE;
  let changed = to / MINUTE;
  while (changed - same > 1) {
    const middle = Math.floor((same + changed) / 2);
    if (zoneOffset(zone, middle * MINUTE) === offset) same = middle;
    else changed = middle;
  }

  return changed * MINUTE;
}

export function zoneTransitions(zone: string, fromYear: number, toYear: number): Transition[] {
  const transitions: Transition[] = [];
  const end = Date.UTC(toYear + 1, 0, 1);
  let at = Date.UTC(fromYear, 0, 1);
  let offset = zoneOffset(zone, at);
  while (at < end) {
    const next = Math.min(at + DAY, end);
    if (zoneOffset(zone, next) === offset) {
      at = next;
      continue;
    }
    const changeAt = firstMinuteWithNewOffset(zone, at, next, offset);
    const after = zoneOffset(zone, changeAt);
    transitions.push({at: changeAt, before: offset, after});
    offset = after;
    at = changeAt;
  }

  return transitions;
}
