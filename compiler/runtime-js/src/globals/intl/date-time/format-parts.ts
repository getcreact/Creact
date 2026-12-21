import type {Part} from "../types.js";
import {calendarName, dateList, dateListEntry, WIDTH_INDEX} from "./calendar-data.js";
import {hourValue} from "./hour-cycle.js";
import {joinGlue} from "./template.js";
import type {CrDateFormatter, CrInstant, CrPatternPlan, CrToken, Width} from "./types.js";
import {timeZoneName} from "./zone-name.js";

const PART_TYPES: Readonly<Record<string, string>> = {
  G: "era",
  y: "year",
  M: "month",
  L: "month",
  E: "weekday",
  c: "weekday",
  d: "day",
  a: "dayPeriod",
  B: "dayPeriod",
  h: "hour",
  H: "hour",
  K: "hour",
  k: "hour",
  m: "minute",
  s: "second",
  S: "fractionalSecond",
  z: "timeZoneName",
};

export function textWidth(count: number): Width {
  return count === 4 ? "long" : count === 5 ? "narrow" : "short";
}

function padded(value: number, count: number): string {
  return String(value).padStart(Math.min(count, 2), "0");
}

function dayPeriodName(dataKey: string, width: Width, hour: number): string {
  const list = dateList(dataKey, "dp");
  const periodByHour = list[list.length - 3 + WIDTH_INDEX[width]] ?? "";

  return list[Number.parseInt(periodByHour.charAt(hour), 36)] ?? "";
}

function eraName(formatter: CrDateFormatter, count: number, year: number, styled: boolean): string {
  const width = styled ? textWidth(count === 1 ? 3 : count) : (formatter.fields.era ?? "short");

  return dateListEntry(formatter.dataKey, "er", WIDTH_INDEX[width] * 2 + (year > 0 ? 1 : 0));
}

function eraYear(year: number, count: number): string {
  const yearOfEra = year > 0 ? year : 1 - year;

  return count === 2 ? padded(yearOfEra % 100, 2) : String(yearOfEra);
}

function monthText(formatter: CrDateFormatter, letter: string, count: number, month: number, styled: boolean): string {
  if (count <= 2) return padded(month, count);
  const width = styled ? textWidth(count) : (formatter.fields.month as Width);

  return calendarName(formatter.dataKey, letter === "M" ? "mo" : "ms", width, 12, month - 1);
}

function weekdayName(formatter: CrDateFormatter, letter: string, count: number, weekday: number, styled: boolean): string {
  const width = styled ? textWidth(count) : (formatter.fields.weekday ?? "short");

  return calendarName(formatter.dataKey, letter === "E" ? "wd" : "ws", width, 7, weekday);
}

function zoneText(formatter: CrDateFormatter, count: number, instant: CrInstant, styled: boolean): string {
  const style = styled ? (count >= 4 ? "long" : "short") : (formatter.fields.timeZoneName ?? "short");

  return timeZoneName(formatter, instant, style);
}

function fieldValue(formatter: CrDateFormatter, letter: string, count: number, instant: CrInstant, styled: boolean): string {
  const clock = instant.wallClock;
  switch (letter) {
    case "G":
      return eraName(formatter, count, clock.year, styled);
    case "y":
      return eraYear(clock.year, count);
    case "M":
    case "L":
      return monthText(formatter, letter, count, clock.month, styled);
    case "E":
    case "c":
      return weekdayName(formatter, letter, count, clock.weekday, styled);
    case "d":
      return padded(clock.day, count);
    case "a":
      return dateListEntry(formatter.dataKey, "ap", clock.hour < 12 ? 0 : 1);
    case "B":
      return dayPeriodName(formatter.dataKey, formatter.fields.dayPeriod ?? "short", clock.hour);
    case "h":
    case "H":
    case "K":
    case "k":
      return padded(hourValue(clock.hour, formatter.hourCycle ?? "h23"), count);
    case "m":
      return padded(clock.minute, count);
    case "s":
      return padded(clock.second, count);
    case "S":
      return String(clock.millisecond)
        .padStart(3, "0")
        .slice(0, formatter.fields.fractionalSecondDigits ?? count);
    case "z":
      return zoneText(formatter, count, instant, styled);
    default:
      return letter.repeat(count);
  }
}

export function formatTokens(formatter: CrDateFormatter, tokens: readonly CrToken[], instant: CrInstant, styled: boolean): Part[] {
  return tokens.map((token) =>
    "literal" in token ? {type: "literal", value: token.literal} : {type: PART_TYPES[token.letter] ?? "literal", value: fieldValue(formatter, token.letter, token.count, instant, styled)},
  );
}

function literalPart(value: string): Part {
  return {type: "literal", value};
}

export function formatPlan(formatter: CrDateFormatter, plan: CrPatternPlan, instant: CrInstant): Part[] {
  const date = plan.date ? formatTokens(formatter, plan.date, instant, plan.styled) : [];
  const time = plan.time ? formatTokens(formatter, plan.time, instant, plan.styled) : [];

  return plan.glue ? joinGlue(plan.glue, date, time, literalPart) : [...date, ...time];
}

export function mergeLiterals<T extends Part & {source?: string}>(parts: readonly T[]): T[] {
  const merged: T[] = [];
  for (const part of parts) {
    const last = merged[merged.length - 1];
    if (last?.type === "literal" && part.type === "literal" && last.source === part.source) {
      last.value += part.value;
    } else if (part.value !== "" || part.type !== "literal") {
      merged.push({...part});
    }
  }

  return merged;
}
