import {DAY, HOUR, HOUR_CYCLES, PROBES} from "./constants.ts";
import {normalizeSpaces, quoteLiteral} from "./parts.ts";
import type {HourCycle, RangeData} from "./types.ts";

type RangePart = Intl.DateTimeRangeFormatPart;

const RANGE_MARKERS: Readonly<Record<RangePart["source"], string>> = {startRange: "<", endRange: ">", shared: "="};
const DATE_FIELDS: readonly string[] = ["year", "month", "day"];
const TIME_FIELDS: readonly Intl.DateTimeFormatOptions[] = [{hour: "numeric", minute: "numeric"}, {hour: "numeric"}];

function rangeParts(locale: string, options: Intl.DateTimeFormatOptions, start: number, end: number): RangePart[] {
  return new Intl.DateTimeFormat(locale, {timeZone: "UTC", ...options}).formatRangeToParts(start, end);
}

function hourToken(part: RangePart, options: Intl.DateTimeFormatOptions): string {
  const is24Hour = (/^\d+$/.test(part.value) && Number(part.value) > 12) || options.hourCycle === "h23";

  return (is24Hour ? "H" : "h").repeat(part.value.length);
}

function rangePartToken(part: RangePart, options: Intl.DateTimeFormatOptions): string {
  if (part.type === "literal") return quoteLiteral(part.value);
  if (part.type === "hour") return hourToken(part, options);
  if (part.type === "minute") return "m".repeat(part.value.length);
  if (part.type === "dayPeriod") return "a";
  throw new Error(`range part ${part.type}`);
}

function rangeTemplate(locale: string, options: Intl.DateTimeFormatOptions, start: number, end: number): string {
  let out = "";
  let source: RangePart["source"] = "shared";
  for (const part of rangeParts(locale, options, start, end)) {
    if (part.source !== source) {
      out += RANGE_MARKERS[part.source];
      source = part.source;
    }
    out += rangePartToken(part, options);
  }

  return out;
}

function rangeFallback(locale: string, start: number): string {
  const parts = rangeParts(locale, {dateStyle: "medium", timeStyle: "short"}, start, start + 3 * DAY + HOUR);
  const between = parts.slice(
    parts.findLastIndex((part) => part.source === "startRange") + 1,
    parts.findIndex((part) => part.source === "endRange"),
  );
  const fallback = normalizeSpaces(between.map((part) => part.value).join(""));
  if (!fallback || between.some((part) => part.type !== "literal")) throw new Error(`range ${locale}`);

  return fallback;
}

function rangeDateGlue(locale: string, start: number): string {
  const parts = rangeParts(locale, {year: "numeric", month: "short", day: "numeric", hour: "numeric", minute: "numeric"}, start, start + 2 * HOUR);
  let lastDate = parts.findIndex((part) => part.source === "startRange") - 1;
  while (lastDate >= 0 && !DATE_FIELDS.includes(parts[lastDate]?.type ?? "")) lastDate--;
  const glue = parts[lastDate + 1];
  if (lastDate < 0 || glue?.type !== "literal") throw new Error(`range glue ${locale}`);

  return `{1}${quoteLiteral(glue.value)}{0}`;
}

function rangeDeltas(hourCycle: HourCycle): number[] {
  return hourCycle === "h12" ? [3 * HOUR, 14 * HOUR] : [3 * HOUR];
}

export function rangeData(locale: string): RangeData {
  const start = PROBES[0] ?? 0;
  const times: Record<HourCycle, string[]> = {h12: [], h23: []};
  for (const fields of TIME_FIELDS) {
    for (const hourCycle of HOUR_CYCLES) {
      times[hourCycle].push(...rangeDeltas(hourCycle).map((delta) => rangeTemplate(locale, {...fields, hourCycle}, start, start + delta)));
    }
  }

  return {fallback: rangeFallback(locale, start), times, rangeGlue: rangeDateGlue(locale, start)};
}
