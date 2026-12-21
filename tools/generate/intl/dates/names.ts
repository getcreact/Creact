import {dateParts, normalizeSpaces, partValue} from "./parts.ts";
import type {Names, Width, WidthLists} from "./types.ts";

type NameField = "month" | "weekday";

const MONTH_CONTEXTS: readonly Intl.DateTimeFormatOptions[] = [{day: "numeric"}, {day: "numeric", year: "numeric"}, {weekday: "long", day: "numeric", year: "numeric"}, {year: "numeric"}];

const WEEKDAY_CONTEXTS: readonly Intl.DateTimeFormatOptions[] = [
  {day: "numeric"},
  {month: "long", day: "numeric"},
  {month: "numeric", day: "numeric"},
  {year: "numeric", month: "long", day: "numeric"},
  {year: "numeric", month: "short", day: "numeric"},
  {year: "numeric", month: "numeric", day: "numeric"},
];

function monthAt(index: number): number {
  return Date.UTC(2026, index, 15, 12);
}

function dayAt(index: number): number {
  return Date.UTC(2026, 1, 1 + index, 12);
}

export function dayPeriodNames(locale: string, width: Width): string[] {
  const formatter = new Intl.DateTimeFormat(locale, {dayPeriod: width, timeZone: "UTC"});

  return Array.from({length: 24}, (_, hour) => normalizeSpaces(formatter.format(Date.UTC(2026, 0, 1, hour))));
}

function fieldNames(locale: string, options: Intl.DateTimeFormatOptions, field: NameField, count: number, at: (index: number) => number): string[] {
  return Array.from({length: count}, (_, i) => partValue(dateParts(locale, options, at(i)), field));
}

function formatNames(
  locale: string,
  field: NameField,
  width: Width,
  standalone: readonly string[],
  count: number,
  at: (index: number) => number,
  contexts: readonly Intl.DateTimeFormatOptions[],
): readonly string[] {
  for (const context of contexts) {
    const list = fieldNames(locale, {...context, [field]: width}, field, count, at);
    if (list.join() !== standalone.join() && !list.some((value) => /^\d+$/.test(value))) return list;
  }

  return standalone;
}

function eraNames(locale: string, width: Width): string[] {
  return [Date.UTC(-1, 0, 1), Date.UTC(2026, 0, 1)].map((time) => partValue(dateParts(locale, {era: width, year: "numeric"}, time), "era"));
}

function ampmNames(locale: string): string[] {
  return [3, 15].map((hour) => partValue(dateParts(locale, {hour: "numeric", hourCycle: "h12"}, Date.UTC(2026, 0, 1, hour)), "dayPeriod"));
}

function widthLists(names: (width: Width) => readonly string[]): WidthLists {
  return {long: names("long"), short: names("short"), narrow: names("narrow")};
}

export function localeNames(locale: string): Names {
  const monthStand = widthLists((width) => fieldNames(locale, {month: width}, "month", 12, monthAt));
  const dayStand = widthLists((width) => fieldNames(locale, {weekday: width}, "weekday", 7, dayAt));

  return {
    monthFormat: widthLists((width) => formatNames(locale, "month", width, monthStand[width], 12, monthAt, MONTH_CONTEXTS)),
    monthStand,
    dayFormat: widthLists((width) => formatNames(locale, "weekday", width, dayStand[width], 7, dayAt, WEEKDAY_CONTEXTS)),
    dayStand,
    era: widthLists((width) => eraNames(locale, width)),
    ampm: ampmNames(locale),
    flexible: dayPeriodNames(locale, "short"),
  };
}
