import {defineIntlTag, receiverSlots} from "../define.js";
import {resolveLocale} from "../locale/resolve.js";
import {shiftDecimal, toDecimal} from "../number/decimal.js";
import {NOTATIONS, readDigitOptions, resolvedDigits, resolvedRounding} from "../number/digit-options.js";
import {roundScaled} from "../number/number-digits.js";
import {numberLocale} from "../number/number-locale.js";
import type {Notation, NumberScaling} from "../number/types.js";
import {checkLocaleMatcher, coerceOptions, NOT_AN_OBJECT, stringOption, supportedLocales} from "../options.js";
import {categoryOfNumber, categoryOfRounded, pluralCategories} from "./plural-category.js";
import {pluralRange, rulesFor} from "./plural-rule-tables.js";
import type {CrPluralCategory, CrPluralType, Rule} from "./types.js";

const PLURAL_TYPES: readonly CrPluralType[] = ["cardinal", "ordinal"];

interface CrPluralRulesOptions {
  localeMatcher?: "lookup" | "best fit";
  type?: CrPluralType;
  notation?: Notation;
  minimumIntegerDigits?: number;
  minimumFractionDigits?: number;
  maximumFractionDigits?: number;
  minimumSignificantDigits?: number;
  maximumSignificantDigits?: number;
  roundingIncrement?: number;
  roundingMode?: string;
  roundingPriority?: "auto" | "morePrecision" | "lessPrecision";
  trailingZeroDisplay?: "auto" | "stripIfInteger";
}

interface CrResolvedPluralRulesOptions {
  locale: string;
  type: CrPluralType;
  notation: Notation;
  minimumIntegerDigits: number;
  minimumFractionDigits?: number;
  maximumFractionDigits?: number;
  minimumSignificantDigits?: number;
  maximumSignificantDigits?: number;
  pluralCategories: CrPluralCategory[];
  roundingIncrement: number;
  roundingMode: string;
  roundingPriority: string;
  trailingZeroDisplay: string;
}

interface PluralRulesSlots {
  readonly locale: string;
  readonly dataKey: string;
  readonly type: CrPluralType;
  readonly rule: Rule;
  readonly scaling: NumberScaling;
}

const slots = new WeakMap<object, PluralRulesSlots>();

function slotsOf(pluralRules: unknown, method: string): PluralRulesSlots {
  return receiverSlots(slots, pluralRules, `Intl.PluralRules.prototype.${method}`);
}

function toNumber(value: unknown): number {
  return +(value as number);
}

function compactTableFor(dataKey: string, notation: Notation): readonly string[] {
  return notation === "compact" ? numberLocale(dataKey).compactShort : [];
}

function selectScaledCategory(rule: Rule, x: number, scaling: NumberScaling): CrPluralCategory {
  const decimal = toDecimal(x);
  if (typeof decimal === "number") return "other";
  const {value, fractionDigits, exponent} = roundScaled(scaling, decimal);

  return categoryOfRounded(rule, shiftDecimal(value, exponent), Math.max(0, fractionDigits - exponent), exponent);
}

function selectCategory({rule, scaling}: PluralRulesSlots, x: number): CrPluralCategory {
  if (scaling.notation === "standard") return categoryOfNumber(rule, x, scaling.digits, 0);

  return selectScaledCategory(rule, x, scaling);
}

export class CrPluralRules {
  constructor(locales?: string | readonly string[], options?: CrPluralRulesOptions) {
    const {locale, dataKey} = resolveLocale(locales);
    const rulesOptions = coerceOptions(options, NOT_AN_OBJECT);
    checkLocaleMatcher(rulesOptions);
    const type = stringOption(rulesOptions, "type", PLURAL_TYPES, "cardinal");
    const notation = stringOption(rulesOptions, "notation", NOTATIONS, "standard");
    const digits = readDigitOptions(rulesOptions, 0, 3, notation);
    const scaling = {notation, compactTable: compactTableFor(dataKey, notation), digits};
    slots.set(this, {locale, dataKey, type, rule: rulesFor(dataKey, type), scaling});
  }

  select(n: unknown): CrPluralCategory {
    return selectCategory(slotsOf(this, "select"), toNumber(n));
  }

  selectRange(start: unknown, end: unknown): CrPluralCategory {
    const rulesSlots = slotsOf(this, "selectRange");
    if (start === undefined || end === undefined) throw new TypeError("start and end are required");
    const x = toNumber(start);
    const y = toNumber(end);
    if (Number.isNaN(x) || Number.isNaN(y)) throw new RangeError("Invalid number range");

    return pluralRange(rulesSlots.dataKey, selectCategory(rulesSlots, x), selectCategory(rulesSlots, y));
  }

  resolvedOptions(): CrResolvedPluralRulesOptions {
    const rulesSlots = slotsOf(this, "resolvedOptions");

    return {
      locale: rulesSlots.locale,
      type: rulesSlots.type,
      notation: rulesSlots.scaling.notation,
      ...resolvedDigits(rulesSlots.scaling.digits),
      pluralCategories: pluralCategories(rulesSlots.dataKey, rulesSlots.type),
      ...resolvedRounding(rulesSlots.scaling.digits),
    };
  }

  static supportedLocalesOf(locales: unknown, options: unknown = undefined): string[] {
    return supportedLocales(locales, options, NOT_AN_OBJECT);
  }
}

defineIntlTag(CrPluralRules.prototype, "Intl.PluralRules");
