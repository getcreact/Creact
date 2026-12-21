import {canonicalizeLocaleList, formatLocale} from "../locale/canonical.js";
import {resolveLocale} from "../locale/resolve.js";
import type {CrLocaleParts} from "../locale/types.js";
import {booleanOption, checkLocaleMatcher, coerceOptions, dropUnusedKeyword, NULL_TO_OBJECT, numberOption, stringOption, typeSequenceOption} from "../options.js";
import {localTimeZone} from "../time-zone/local-zone.js";
import {canonicalTimeZone} from "../time-zone/names.js";
import {HOUR_CYCLES, isTwelveHour, localeHourCycles} from "./hour-cycle.js";
import {planForFields, planForStyles, STYLES} from "./pattern-plan.js";
import type {CrDateDefaults, CrDateFormatter, CrDateRequired, CrDateTimeFields, FieldName, HourCycle, Style} from "./types.js";
import type {Options} from "../types.js";

export const FIELD_VALUES: ReadonlyArray<readonly [FieldName, readonly string[]]> = [
  ["weekday", ["narrow", "short", "long"]],
  ["era", ["narrow", "short", "long"]],
  ["year", ["2-digit", "numeric"]],
  ["month", ["2-digit", "numeric", "narrow", "short", "long"]],
  ["day", ["2-digit", "numeric"]],
  ["dayPeriod", ["narrow", "short", "long"]],
  ["hour", ["2-digit", "numeric"]],
  ["minute", ["2-digit", "numeric"]],
  ["second", ["2-digit", "numeric"]],
  ["fractionalSecondDigits", []],
  ["timeZoneName", ["short", "long", "shortOffset", "longOffset", "shortGeneric", "longGeneric"]],
];

interface CrHourOptions {
  readonly hour12: boolean | undefined;
  readonly hourCycle: HourCycle | undefined;
}

function dropUnusedExtensions(unicode: CrLocaleParts["unicode"], calendar: string | undefined, numberingSystem: string | undefined, hours: CrHourOptions): void {
  dropUnusedKeyword(unicode, "ca", "gregory", calendar);
  dropUnusedKeyword(unicode, "nu", "latn", numberingSystem);
  const cycle = unicode.hc;
  if (cycle === undefined) return;
  const unknown = !HOUR_CYCLES.includes(cycle as HourCycle);
  if (unknown || hours.hour12 !== undefined || (hours.hourCycle ?? cycle) !== cycle) delete unicode.hc;
}

function resolveTimeZone(value: unknown): string {
  if (value === undefined) return localTimeZone();
  const canonical = canonicalTimeZone(String(value));
  if (canonical === null) throw new RangeError(`Invalid time zone specified: ${String(value)}`);

  return canonical;
}

function fieldOption(options: Options, name: FieldName, values: readonly string[]): string | number | undefined {
  if (name === "fractionalSecondDigits") return numberOption(options[name], 1, 3, undefined, name);

  return stringOption(options, name, values, undefined);
}

function readFields(options: Options): CrDateTimeFields {
  const fields: Record<string, string | number> = {};
  for (const [name, values] of FIELD_VALUES) {
    const value = fieldOption(options, name, values);
    if (value !== undefined) fields[name] = value;
  }

  return fields as CrDateTimeFields;
}

function checkStyleFields(fields: CrDateTimeFields, dateStyle: Style | undefined, timeStyle: Style | undefined, required: CrDateRequired): void {
  const explicit = Object.keys(fields)[0];
  if (explicit) throw new TypeError(`Can't set option ${explicit} when ${dateStyle !== undefined ? "dateStyle" : "timeStyle"} is used`);
  if (required === "date" && timeStyle !== undefined && dateStyle === undefined) throw new TypeError("Invalid option : timeStyle");
  if (required === "time" && dateStyle !== undefined && timeStyle === undefined) throw new TypeError("Invalid option : dateStyle");
}

function applyDefaults(fields: CrDateTimeFields, required: CrDateRequired, defaults: CrDateDefaults): void {
  const hasDate = required !== "time" && (fields.weekday ?? fields.year ?? fields.month ?? fields.day) !== undefined;
  const hasTime = required !== "date" && (fields.dayPeriod ?? fields.hour ?? fields.minute ?? fields.second ?? fields.fractionalSecondDigits) !== undefined;
  if (hasDate || hasTime) return;
  if (defaults !== "time") fields.year = fields.month = fields.day = "numeric";
  if (defaults !== "date") fields.hour = fields.minute = fields.second = "numeric";
}

function resolveHourCycle(dataKey: string, hours: CrHourOptions, extension: string | undefined): HourCycle {
  const cycles = localeHourCycles(dataKey);
  if (hours.hour12 === true) return cycles.twelve;
  if (hours.hour12 === false) return "h23";

  return hours.hourCycle ?? (extension as HourCycle | undefined) ?? cycles.fallback;
}

export function dateFormatterFor(locales: unknown, options: unknown, required: CrDateRequired, defaults: CrDateDefaults): CrDateFormatter {
  const requestedLocales = canonicalizeLocaleList(locales);
  const coerced = coerceOptions(options, NULL_TO_OBJECT);
  checkLocaleMatcher(coerced);
  const calendar = typeSequenceOption(coerced, "calendar");
  const numberingSystem = typeSequenceOption(coerced, "numberingSystem");
  const hour12 = booleanOption(coerced, "hour12");
  const hourCycleOption = stringOption(coerced, "hourCycle", HOUR_CYCLES, undefined);
  const hours: CrHourOptions = {hour12, hourCycle: hour12 === undefined ? hourCycleOption : undefined};

  const resolved = resolveLocale(requestedLocales, ["ca", "hc", "nu"]);
  const unicode = resolved.parts.unicode;
  dropUnusedExtensions(unicode, calendar, numberingSystem, hours);
  const locale = formatLocale(resolved.parts);
  const timeZone = resolveTimeZone(coerced.timeZone);

  const fields = readFields(coerced);
  stringOption(coerced, "formatMatcher", ["basic", "best fit"] as const, "best fit");
  const dateStyle = stringOption(coerced, "dateStyle", STYLES, undefined);
  const timeStyle = stringOption(coerced, "timeStyle", STYLES, undefined);
  const styled = dateStyle !== undefined || timeStyle !== undefined;
  if (styled) checkStyleFields(fields, dateStyle, timeStyle, required);
  else applyDefaults(fields, required, defaults);

  const showsHour = fields.hour !== undefined || timeStyle !== undefined;
  const hourCycle = showsHour ? resolveHourCycle(resolved.dataKey, hours, unicode.hc) : undefined;
  const plan = styled ? planForStyles(resolved.dataKey, dateStyle, timeStyle, isTwelveHour(hourCycle)) : planForFields(resolved.dataKey, fields, hourCycle);

  return {locale, dataKey: resolved.dataKey, timeZone, hourCycle, fields, dateStyle, timeStyle, plan};
}
