import {sameParts, tagParts} from "../parts.js";
import {dateListEntry} from "./calendar-data.js";
import {formatPlan, formatTokens, mergeLiterals} from "./format-parts.js";
import {isTwelveHour} from "./hour-cycle.js";
import {planForFields} from "./pattern-plan.js";
import parseRangeTemplate from "./range-template.js";
import {joinGlue, parseGlue} from "./template.js";
import type {CrDateFormatter, CrDateTimeFields, CrInstant, CrPatternPlan, CrToken, CrWallClock} from "./types.js";
import {instantOf, toTimeValue} from "./wall-clock.js";
import type {Part, RangePart, RangeSource} from "../types.js";

const NUMERIC_DATE = {year: "numeric", month: "numeric", day: "numeric"} as const;
const RANGE_FALLBACK = 0;
const RANGE_DATE_GLUE = 7;
const TIME_FIELD_LETTERS = "hHKkmsSaBz";
const DATE_FIELD_LETTERS = "yMLdEc";

function sharedLiteral(value: string): RangePart {
  return {type: "literal", value, source: "shared"};
}

function lastFieldIndex(parts: readonly Part[]): number {
  let last = parts.length - 1;
  while (last >= 0 && parts[last]?.type === "literal") last--;

  return last;
}

function tagSpan(parts: readonly Part[], source: RangeSource): RangePart[] {
  const firstField = parts.findIndex((part) => part.type !== "literal");
  const first = firstField < 0 ? parts.length : firstField;
  const last = lastFieldIndex(parts);

  return parts.map((part, index) => ({
    type: part.type,
    value: part.value,
    source: index < first || index > last ? "shared" : source,
  }));
}

function fallbackRange(dataKey: string, start: readonly Part[], end: readonly Part[]): RangePart[] {
  return [...tagSpan(start, "startRange"), sharedLiteral(dateListEntry(dataKey, "rg", RANGE_FALLBACK)), ...tagSpan(end, "endRange")];
}

function sameDay(start: CrWallClock, end: CrWallClock): boolean {
  return start.year === end.year && start.month === end.month && start.day === end.day;
}

function rangeTemplateIndex(formatter: CrDateFormatter, base: number, start: CrInstant, end: CrInstant): number {
  if (!isTwelveHour(formatter.hourCycle)) return base === 3 ? 5 : 6;
  const samePeriod = start.wallClock.hour < 12 === end.wallClock.hour < 12;

  return (base === 3 ? 1 : 3) + (samePeriod ? 0 : 1);
}

function zoneSuffix(time: readonly CrToken[]): CrToken[] {
  const zoneIndex = time.findIndex((token) => "letter" in token && token.letter === "z");
  const zone = time[zoneIndex];
  if (!zone) return [];
  const before = time[zoneIndex - 1];

  return before && "literal" in before ? [before, zone] : [zone];
}

function timeRange(formatter: CrDateFormatter, plan: CrPatternPlan, time: readonly CrToken[], start: CrInstant, end: CrInstant): RangePart[] {
  const format = (tokens: readonly CrToken[], instant: CrInstant) => formatTokens(formatter, tokens, instant, plan.styled);
  const base = plan.timeKey & 15;
  if (plan.flexible || (base !== 1 && base !== 3)) {
    return fallbackRange(formatter.dataKey, format(time, start), format(time, end));
  }

  const template = parseRangeTemplate(dateListEntry(formatter.dataKey, "rg", rangeTemplateIndex(formatter, base, start, end)));
  const suffix = plan.timeKey & 16 ? [...template.suffix, ...zoneSuffix(time)] : template.suffix;

  return [
    ...tagParts(format(template.prefix, start), "shared"),
    ...tagParts(format(template.start, start), "startRange"),
    sharedLiteral(template.separator),
    ...tagParts(format(template.end, end), "endRange"),
    ...tagParts(format(suffix, start), "shared"),
  ];
}

function planLetters(plan: CrPatternPlan): string {
  let letters = "";
  for (const tokens of [plan.date, plan.time]) for (const token of tokens ?? []) if ("letter" in token) letters += token.letter;

  return letters;
}

function widenedFields(formatter: CrDateFormatter, start: CrWallClock, end: CrWallClock): CrDateTimeFields | null {
  const yearDiffers = start.year !== end.year;
  const monthDiffers = yearDiffers || start.month !== end.month;
  const letters = planLetters(formatter.plan);
  const hasAny = (candidates: string) => [...candidates].some((letter) => letters.includes(letter));
  const hasTime = hasAny(TIME_FIELD_LETTERS);
  const fields: CrDateTimeFields = {...formatter.fields};
  if (!hasAny(DATE_FIELD_LETTERS)) {
    if (!hasTime) return null;
    Object.assign(fields, NUMERIC_DATE);
  } else {
    if (!hasTime && !hasAny("d")) return null;
    fields.day ??= "numeric";
    if (monthDiffers) fields.month ??= "numeric";
    if (yearDiffers) fields.year ??= "numeric";
  }
  const original = formatter.fields;

  return fields.year === original.year && fields.month === original.month && fields.day === original.day ? null : fields;
}

function widenedPlan(formatter: CrDateFormatter, start: CrWallClock, end: CrWallClock): CrPatternPlan | null {
  if (sameDay(start, end) || formatter.dateStyle !== undefined) return null;

  if (formatter.timeStyle !== undefined) {
    const date = planForFields(formatter.dataKey, NUMERIC_DATE, undefined).date;

    return {...formatter.plan, date, glue: parseGlue(dateListEntry(formatter.dataKey, "gl", 0))};
  }
  const fields = widenedFields(formatter, start, end);

  return fields && planForFields(formatter.dataKey, fields, formatter.hourCycle);
}

function sameDayRange(formatter: CrDateFormatter, plan: CrPatternPlan, time: readonly CrToken[], start: CrInstant, end: CrInstant): RangePart[] {
  const timeParts = timeRange(formatter, plan, time, start, end);
  if (!plan.date) return timeParts;
  const date = tagParts(formatTokens(formatter, plan.date, start, plan.styled), "shared");
  const glue = parseGlue(dateListEntry(formatter.dataKey, "rg", RANGE_DATE_GLUE));

  return joinGlue(glue, date, timeParts, sharedLiteral);
}

export function formatRangeParts(formatter: CrDateFormatter, startDate: unknown, endDate: unknown): RangePart[] {
  if (startDate === undefined || endDate === undefined) throw new TypeError("startDate and endDate must not be undefined");
  const start = instantOf(formatter, toTimeValue(startDate));
  const end = instantOf(formatter, toTimeValue(endDate));
  const plan = widenedPlan(formatter, start.wallClock, end.wallClock) ?? formatter.plan;

  const startParts = formatPlan(formatter, plan, start);
  const endParts = formatPlan(formatter, plan, end);
  if (sameParts(startParts, endParts)) return mergeLiterals(tagParts(startParts, "shared"));

  const dayPlan = plan.split ?? plan;
  if (sameDay(start.wallClock, end.wallClock) && dayPlan.time) {
    return mergeLiterals(sameDayRange(formatter, dayPlan, dayPlan.time, start, end));
  }

  return mergeLiterals(fallbackRange(formatter.dataKey, startParts, endParts));
}
