import {dateListEntry} from "./calendar-data.js";
import {isTwelveHour} from "./hour-cycle.js";
import {localePattern, patternKeyIndex, twoDigitException} from "./locale-patterns.js";
import {parseGlue, parseTemplate} from "./template.js";
import type {CrDateTimeFields, CrPatternPlan, CrToken, FieldName, HourCycle, Style} from "./types.js";

export const STYLES: readonly Style[] = ["full", "long", "medium", "short"];

const NUMERIC_FIELDS: readonly FieldName[] = ["year", "month", "day", "hour", "minute", "second"];
const DATE_FIELD_MASK = 7;
const TIME_FIELD_MASK = 56;
const WIDTH_FIELDS: Readonly<Record<string, FieldName>> = {
  y: "year",
  M: "month",
  L: "month",
  d: "day",
  h: "hour",
  H: "hour",
};

interface CrDateKey {
  readonly weekday: number;
  readonly era: number;
  readonly year: number;
  readonly month: number;
  readonly day: number;
}

function adjustedWidth(token: CrToken, fields: CrDateTimeFields): CrToken {
  if (!("letter" in token)) return token;
  const field = WIDTH_FIELDS[token.letter];
  const requested = field ? fields[field] : undefined;
  if (requested !== "2-digit" && requested !== "numeric") return token;
  if ((token.letter === "M" || token.letter === "L") && token.count > 2) return token;
  if (field === "hour" && requested !== "2-digit") return token;

  return {letter: token.letter, count: requested === "2-digit" ? 2 : 1};
}

function twoDigitMask(fields: CrDateTimeFields): number {
  let mask = 0;
  NUMERIC_FIELDS.forEach((field, index) => {
    if (fields[field] === "2-digit") mask |= 1 << index;
  });

  return mask;
}

function keyPattern(dataKey: string, key: string, fields: CrDateTimeFields): readonly CrToken[] | null {
  const index = patternKeyIndex(key);
  const pattern = index === undefined ? null : localePattern(dataKey, index);
  if (index === undefined || pattern === null) return null;
  const mask = twoDigitMask(fields);
  if (mask === 0) return parseTemplate(pattern);
  const keyMask = key.startsWith("d") ? mask & DATE_FIELD_MASK : mask & TIME_FIELD_MASK;
  const exception = twoDigitException(dataKey, index, keyMask);

  return exception !== null ? parseTemplate(exception) : parseTemplate(pattern).map((token) => adjustedWidth(token, fields));
}

function monthKey(month: CrDateTimeFields["month"]): number {
  if (month === undefined) return 0;
  if (month === "numeric" || month === "2-digit") return 1;

  return month === "long" ? 3 : 2;
}

function dateKeyOf(fields: CrDateTimeFields): CrDateKey {
  return {
    weekday: fields.weekday === undefined ? 0 : fields.weekday === "long" ? 2 : 1,
    era: fields.era === undefined ? 0 : 1,
    year: fields.year === undefined ? 0 : 1,
    month: monthKey(fields.month),
    day: fields.day === undefined ? 0 : 1,
  };
}

function timeKeyOf(fields: CrDateTimeFields): number {
  return (
    (fields.hour !== undefined ? 1 : 0) |
    (fields.minute !== undefined ? 2 : 0) |
    (fields.second !== undefined ? 4 : 0) |
    (fields.fractionalSecondDigits !== undefined ? 8 : 0) |
    (fields.timeZoneName !== undefined ? 16 : 0)
  );
}

function datePattern(dataKey: string, key: CrDateKey, fields: CrDateTimeFields): readonly CrToken[] | null {
  const {weekday, era, year, month, day} = key;
  if (weekday + era + year + month + day === 0) return null;

  const exact = keyPattern(dataKey, `d${weekday}${era}${year}${month}${day}`, fields);
  if (exact) return exact;

  return [...(keyPattern(dataKey, `d${weekday}0${year}${month}${day}`, fields) ?? []), {literal: " "}, {letter: "G", count: 1}];
}

function timePattern(dataKey: string, timeKey: number, fields: CrDateTimeFields, twelve: boolean, flexible: boolean): readonly CrToken[] | null {
  if (timeKey === 0) return flexible ? parseTemplate("B") : null;
  const key = flexible && twelve && timeKey & 1 ? `h12B-${timeKey}` : `${twelve ? "h12" : "h23"}-${timeKey}`;

  return keyPattern(dataKey, key, fields);
}

function isWeekdayWithTime(key: CrDateKey, timeKey: number, flexible: boolean): boolean {
  return key.weekday > 0 && key.era + key.year + key.month + key.day === 0 && (timeKey === 3 || timeKey === 7) && !flexible;
}

function glueIndex(key: CrDateKey, fields: CrDateTimeFields): number {
  if (key.month === 3) return key.weekday > 0 ? 3 : 2;

  return key.month === 2 && fields.month === "short" ? 1 : 0;
}

export function planForFields(dataKey: string, fields: CrDateTimeFields, hourCycle: HourCycle | undefined): CrPatternPlan {
  const twelve = isTwelveHour(hourCycle);
  const key = dateKeyOf(fields);
  const timeKey = timeKeyOf(fields);
  const flexible = fields.dayPeriod !== undefined;
  const date = datePattern(dataKey, key, fields);
  const time = timePattern(dataKey, timeKey, fields, twelve, flexible);

  const plan: CrPatternPlan = {date, time, glue: null, styled: false, timeKey, flexible};
  if (!date || !time) return plan;
  if (isWeekdayWithTime(key, timeKey, flexible)) {
    const split = {...plan, glue: parseGlue(dateListEntry(dataKey, "gl", 0))};
    const weekdayTime = keyPattern(dataKey, `E${key.weekday}-${twelve ? "h12" : "h23"}-${timeKey}`, fields);

    return {...plan, date: weekdayTime, time: null, split};
  }

  return {...plan, glue: parseGlue(dateListEntry(dataKey, "gl", glueIndex(key, fields)))};
}

function styleTimeKey(timeStyle: Style | undefined): number {
  if (timeStyle === undefined) return 0;
  if (timeStyle === "short") return 3;

  return timeStyle === "medium" ? 7 : 23;
}

function styleGlue(dataKey: string, dateStyle: Style | undefined, timeStyle: Style | undefined): string | null {
  if (dateStyle === undefined || timeStyle === undefined) return null;

  return dateListEntry(dataKey, "sg", STYLES.indexOf(dateStyle));
}

export function planForStyles(dataKey: string, dateStyle: Style | undefined, timeStyle: Style | undefined, twelve: boolean): CrPatternPlan {
  const date = dateStyle ? parseTemplate(dateListEntry(dataKey, "ds", STYLES.indexOf(dateStyle))) : null;
  const time = timeStyle ? parseTemplate(dateListEntry(dataKey, "ts", (twelve ? 0 : 4) + STYLES.indexOf(timeStyle))) : null;
  const glue = styleGlue(dataKey, dateStyle, timeStyle);

  return {date, time, glue: glue === null ? null : parseGlue(glue), styled: true, timeKey: styleTimeKey(timeStyle), flexible: false};
}
