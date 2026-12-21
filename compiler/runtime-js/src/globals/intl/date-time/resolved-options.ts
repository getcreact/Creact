import {textWidth} from "./format-parts.js";
import {FIELD_VALUES} from "./format-options.js";
import {isTwelveHour} from "./hour-cycle.js";
import type {CrDateFormatter, CrDateTimeFields, CrResolvedDateTimeFormatOptions, CrToken, NumericWidth} from "./types.js";

function numericWidth(count: number): NumericWidth {
  return count === 2 ? "2-digit" : "numeric";
}

function resolvedMonth(requested: CrDateTimeFields["month"], count: number): CrDateTimeFields["month"] {
  if (count <= 2) return numericWidth(count);
  if (requested === undefined || requested === "numeric" || requested === "2-digit") return textWidth(count);

  return requested;
}

function recordField(found: CrDateTimeFields, requested: Readonly<CrDateTimeFields>, letter: string, count: number): void {
  if (letter === "E" || letter === "c") found.weekday = requested.weekday ?? textWidth(count);
  else if (letter === "G") found.era = requested.era ?? textWidth(count === 1 ? 3 : count);
  else if (letter === "y") found.year = numericWidth(count);
  else if (letter === "M" || letter === "L") found.month = resolvedMonth(requested.month, count);
  else if (letter === "d") found.day = numericWidth(count);
  else if (letter === "B") found.dayPeriod = requested.dayPeriod ?? "short";
  else if ("hHKk".includes(letter)) found.hour = numericWidth(count);
  else if (letter === "m") found.minute = numericWidth(count);
  else if (letter === "s") found.second = numericWidth(count);
  else if (letter === "S") found.fractionalSecondDigits = requested.fractionalSecondDigits ?? (count as 1 | 2 | 3);
  else if (letter === "z") found.timeZoneName = requested.timeZoneName ?? (count >= 4 ? "long" : "short");
}

function resolvedFields(formatter: CrDateFormatter): CrDateTimeFields {
  const found: CrDateTimeFields = {};
  const tokens: readonly CrToken[] = [...(formatter.plan.date ?? []), ...(formatter.plan.time ?? [])];
  for (const token of tokens) if ("letter" in token) recordField(found, formatter.fields, token.letter, token.count);

  const ordered: Record<string, unknown> = {};
  for (const [name] of FIELD_VALUES) if (found[name] !== undefined) ordered[name] = found[name];

  return ordered as CrDateTimeFields;
}

export default function resolvedDateTimeOptions(formatter: CrDateFormatter): CrResolvedDateTimeFormatOptions {
  const options: CrResolvedDateTimeFormatOptions = {
    locale: formatter.locale,
    calendar: "gregory",
    numberingSystem: "latn",
    timeZone: formatter.timeZone,
  };
  if (formatter.hourCycle !== undefined) {
    options.hourCycle = formatter.hourCycle;
    options.hour12 = isTwelveHour(formatter.hourCycle);
  }
  if (formatter.dateStyle === undefined && formatter.timeStyle === undefined) return Object.assign(options, resolvedFields(formatter));
  if (formatter.dateStyle !== undefined) options.dateStyle = formatter.dateStyle;
  if (formatter.timeStyle !== undefined) options.timeStyle = formatter.timeStyle;

  return options;
}
