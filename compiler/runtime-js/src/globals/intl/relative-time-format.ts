import {defineIntlTag, receiverSlots} from "./define.js";
import {checkLocaleMatcher, coerceOptions, NULL_TO_OBJECT, resolveLatnLocale, stringOption, supportedLocales, typeSequenceOption} from "./options.js";
import {partsToString} from "./parts.js";
import {dateList, pluralOrder, relativeTimeBlockSize} from "./date-time/calendar-data.js";
import {canonicalizeLocaleList} from "./locale/canonical.js";
import {CrNumberFormat} from "./number/number-format.js";
import {pluralCategory} from "./plural/plural-category.js";

type Unit = "year" | "quarter" | "month" | "week" | "day" | "hour" | "minute" | "second";
type Style = "long" | "short" | "narrow";
type Numeric = "always" | "auto";

const UNITS: readonly Unit[] = ["year", "quarter", "month", "week", "day", "hour", "minute", "second"];
const STYLES: readonly Style[] = ["long", "short", "narrow"];
const NUMERICS: readonly Numeric[] = ["always", "auto"];
const PLACEHOLDER = "{0}";

interface CrRelativeTimeFormatOptions {
  readonly localeMatcher?: string;
  readonly numberingSystem?: string;
  readonly style?: Style;
  readonly numeric?: Numeric;
}

interface CrResolvedRelativeTimeFormatOptions {
  locale: string;
  style: Style;
  numeric: Numeric;
  numberingSystem: string;
}

interface CrRelativeTimeFormatPart {
  type: string;
  value: string;
  unit?: Unit;
}

interface CrSlots {
  readonly locale: string;
  readonly dataKey: string;
  readonly style: Style;
  readonly numeric: Numeric;
  readonly numberFormat: CrNumberFormat;
}

interface CrUnitPatterns {
  readonly list: readonly string[];
  readonly categories: readonly string[];
  readonly block: number;
}

const slots = new WeakMap<object, CrSlots>();

function slotsOf(self: unknown, method: string): CrSlots {
  return receiverSlots(slots, self, `Intl.RelativeTimeFormat.prototype.${method}`);
}

function singularUnit(unit: unknown): Unit {
  if (typeof unit === "symbol") throw new TypeError("Cannot convert a Symbol value to a string");
  const name = String(unit);
  const singular = (name.endsWith("s") ? name.slice(0, -1) : name) as Unit;
  if (!UNITS.includes(singular)) throw new RangeError(`Invalid unit argument for format() '${name}'`);

  return singular;
}

function toFiniteNumber(value: unknown): number {
  if (typeof value === "symbol" || typeof value === "bigint") throw new TypeError(`Cannot convert ${typeof value} to a number`);
  const number = Number(value);
  if (!Number.isFinite(number)) throw new RangeError(`Invalid value: ${String(value)}`);

  return number;
}

function unitPatterns(formatter: CrSlots, unit: Unit): CrUnitPatterns {
  const categories = pluralOrder(formatter.dataKey);
  const unitStyle = UNITS.indexOf(unit) * STYLES.length + STYLES.indexOf(formatter.style);

  return {list: dateList(formatter.dataKey, "rt"), categories, block: unitStyle * relativeTimeBlockSize(categories.length)};
}

function isNegative(value: number): boolean {
  return value < 0 || Object.is(value, -0);
}

function namedOffset(patterns: CrUnitPatterns, value: number): string | undefined {
  if (!Number.isInteger(value) || value < -2 || value > 2) return undefined;

  return patterns.list[patterns.block + 2 * patterns.categories.length + value + 2] || undefined;
}

function countPattern(formatter: CrSlots, patterns: CrUnitPatterns, value: number): string {
  const {list, categories} = patterns;
  const start = patterns.block + (isNegative(value) ? categories.length : 0);
  const category = categories.indexOf(pluralCategory(formatter.dataKey, Math.abs(value)));
  const pattern = category < 0 ? undefined : list[start + category];

  return pattern || (list[start + categories.indexOf("other")] ?? "");
}

function numberParts(formatter: CrSlots, value: number, unit: Unit): CrRelativeTimeFormatPart[] {
  return formatter.numberFormat.formatToParts(Math.abs(value)).map((part) => ({type: part.type, value: part.value, unit}));
}

function patternParts(pattern: string, formatted: readonly CrRelativeTimeFormatPart[]): CrRelativeTimeFormatPart[] {
  const at = pattern.indexOf(PLACEHOLDER);
  const before = pattern.slice(0, at);
  const after = pattern.slice(at + PLACEHOLDER.length);
  const parts: CrRelativeTimeFormatPart[] = [];
  if (before !== "") parts.push({type: "literal", value: before});
  parts.push(...formatted);
  if (after !== "") parts.push({type: "literal", value: after});

  return parts;
}

function relativeTimeParts(formatter: CrSlots, value: unknown, unit: unknown): CrRelativeTimeFormatPart[] {
  const number = toFiniteNumber(value);
  const singular = singularUnit(unit);
  const patterns = unitPatterns(formatter, singular);
  const named = formatter.numeric === "auto" ? namedOffset(patterns, number) : undefined;
  if (named !== undefined) return [{type: "literal", value: named}];

  return patternParts(countPattern(formatter, patterns, number), numberParts(formatter, number, singular));
}

export class CrRelativeTimeFormat {
  constructor(locales?: string | readonly string[], options?: CrRelativeTimeFormatOptions) {
    const requested = canonicalizeLocaleList(locales);
    const formatOptions = coerceOptions(options, NULL_TO_OBJECT);
    checkLocaleMatcher(formatOptions);
    const numberingSystem = typeSequenceOption(formatOptions, "numberingSystem");
    const {locale, dataKey} = resolveLatnLocale(requested, numberingSystem);
    const style = stringOption(formatOptions, "style", STYLES, "long");
    const numeric = stringOption(formatOptions, "numeric", NUMERICS, "always");

    slots.set(this, {
      locale,
      dataKey,
      style,
      numeric,
      numberFormat: new CrNumberFormat(locale),
    });
  }

  format(value: unknown, unit: unknown): string {
    return partsToString(relativeTimeParts(slotsOf(this, "format"), value, unit));
  }

  formatToParts(value: unknown, unit: unknown): CrRelativeTimeFormatPart[] {
    return relativeTimeParts(slotsOf(this, "formatToParts"), value, unit);
  }

  resolvedOptions(): CrResolvedRelativeTimeFormatOptions {
    const {locale, style, numeric} = slotsOf(this, "resolvedOptions");

    return {locale, style, numeric, numberingSystem: "latn"};
  }

  static supportedLocalesOf(locales: unknown, options: unknown = undefined): string[] {
    return supportedLocales(locales, options, NULL_TO_OBJECT);
  }
}

defineIntlTag(CrRelativeTimeFormat.prototype, "Intl.RelativeTimeFormat");
