import {CURRENCIES} from "../data/numbers.js";
import {defineIntlTag, receiverSlots} from "../define.js";
import {resolvedDigits, resolvedRounding} from "./digit-options.js";
import {canonicalizeLocaleList} from "../locale/canonical.js";
import {readNumberFormatSpec, readNumberingSystem, SANCTIONED_UNITS} from "./number-format-options.js";
import {numberLayout} from "./number-layout.js";
import {formatParts} from "./number-parts.js";
import {formatRangeParts} from "./number-range.js";
import type {CrNumberFormatOptions, Grouping, Notation, NumberFormatSpec, NumberLayout, SignDisplay, Style} from "./types.js";
import {checkLocaleMatcher, coerceOptions, NOT_AN_OBJECT, resolveLatnLocale, supportedLocales} from "../options.js";
import {partsToString} from "../parts.js";
import type {Part, RangePart} from "../types.js";

interface CrResolvedNumberFormatOptions {
  locale: string;
  numberingSystem: string;
  style: Style;
  currency?: string;
  currencyDisplay?: string;
  currencySign?: string;
  unit?: string;
  unitDisplay?: string;
  minimumIntegerDigits: number;
  minimumFractionDigits?: number;
  maximumFractionDigits?: number;
  minimumSignificantDigits?: number;
  maximumSignificantDigits?: number;
  useGrouping: Grouping;
  notation: Notation;
  compactDisplay?: string;
  signDisplay: SignDisplay;
  roundingIncrement: number;
  roundingMode: string;
  roundingPriority: string;
  trailingZeroDisplay: string;
}

interface NumberFormatSlots {
  readonly locale: string;
  readonly spec: NumberFormatSpec;
  readonly layout: NumberLayout;
  boundFormat?: (value: unknown) => string;
}

const slots = new WeakMap<object, NumberFormatSlots>();

function slotsOf(numberFormat: unknown, method: string): NumberFormatSlots {
  return receiverSlots(slots, numberFormat, `Intl.NumberFormat.prototype.${method}`);
}

function resolvedStyle(spec: NumberFormatSpec) {
  switch (spec.style) {
    case "currency":
      return {
        style: spec.style,
        currency: spec.currency,
        currencyDisplay: spec.currencyDisplay,
        currencySign: spec.currencySign,
      };
    case "unit":
      return {style: spec.style, unit: spec.unit, unitDisplay: spec.unitDisplay};
    default:
      return {style: spec.style};
  }
}

export class CrNumberFormat {
  constructor(locales?: string | readonly string[], options?: CrNumberFormatOptions) {
    const requested = canonicalizeLocaleList(locales);
    const formatOptions = coerceOptions(options, NOT_AN_OBJECT);
    checkLocaleMatcher(formatOptions);
    const {locale, dataKey} = resolveLatnLocale(requested, readNumberingSystem(formatOptions));
    const spec = readNumberFormatSpec(formatOptions, dataKey);
    slots.set(this, {locale, spec, layout: numberLayout(spec)});
  }

  get format(): (value: unknown) => string {
    const formatSlots = slotsOf(this, "format");
    formatSlots.boundFormat ??= (value: unknown) => partsToString(formatParts(formatSlots.layout, value));

    return formatSlots.boundFormat;
  }

  formatToParts(value?: unknown): Part[] {
    return formatParts(slotsOf(this, "formatToParts").layout, value);
  }

  formatRange(start: unknown, end: unknown): string {
    return partsToString(formatRangeParts(slotsOf(this, "formatRange").layout, start, end));
  }

  formatRangeToParts(start: unknown, end: unknown): RangePart[] {
    return formatRangeParts(slotsOf(this, "formatRangeToParts").layout, start, end);
  }

  resolvedOptions(): CrResolvedNumberFormatOptions {
    const {locale, spec} = slotsOf(this, "resolvedOptions");

    return {
      locale,
      numberingSystem: "latn",
      ...resolvedStyle(spec),
      ...resolvedDigits(spec.digits),
      useGrouping: spec.useGrouping,
      notation: spec.notation,
      ...(spec.notation === "compact" && {compactDisplay: spec.compactDisplay}),
      signDisplay: spec.signDisplay,
      ...resolvedRounding(spec.digits),
    };
  }

  static supportedLocalesOf(locales: unknown, options: unknown = undefined): string[] {
    return supportedLocales(locales, options, NOT_AN_OBJECT);
  }
}

defineIntlTag(CrNumberFormat.prototype, "Intl.NumberFormat");

export function supportedCurrencies(): string[] {
  return [...CURRENCIES].sort();
}

export function supportedUnits(): string[] {
  return [...SANCTIONED_UNITS];
}
