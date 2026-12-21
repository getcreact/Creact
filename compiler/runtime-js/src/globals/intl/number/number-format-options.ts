import {CURRENCY_DIGITS} from "../data/numbers.js";
import {NOTATIONS, readDigitOptions} from "./digit-options.js";
import type {CompactDisplay, CurrencyDisplay, CurrencySign, Grouping, Notation, NumberFormatSpec, SignDisplay, Style, StyleSpec, UnitDisplay} from "./types.js";
import {isTypeSequence, stringOption} from "../options.js";
import type {Options} from "../types.js";

type CurrencyStyleSpec = Extract<StyleSpec, {style: "currency"}>;

export const SANCTIONED_UNITS: readonly string[] = (
  "acre bit byte celsius centimeter day degree fahrenheit fluid-ounce foot gallon gigabit gigabyte " +
  "gram hectare hour inch kilobit kilobyte kilogram kilometer liter megabit megabyte meter " +
  "microsecond mile mile-scandinavian milliliter millimeter millisecond minute month nanosecond " +
  "ounce percent petabyte pound second stone terabit terabyte week yard year"
).split(" ");

const STYLES: readonly Style[] = ["decimal", "percent", "currency", "unit"];
const SIGN_DISPLAYS: readonly SignDisplay[] = ["auto", "never", "always", "exceptZero", "negative"];
const UNIT_DISPLAYS: readonly UnitDisplay[] = ["short", "narrow", "long"];
const CURRENCY_DISPLAYS: readonly CurrencyDisplay[] = ["code", "symbol", "narrowSymbol", "name"];
const CURRENCY_SIGNS: readonly CurrencySign[] = ["standard", "accounting"];
const COMPACT_DISPLAYS: readonly CompactDisplay[] = ["short", "long"];
const CURRENCY_CODE = /^[a-z]{3}$/i;
const PER_SEPARATOR = "-per-";

function isWellFormedUnit(unit: string): boolean {
  if (SANCTIONED_UNITS.includes(unit)) return true;
  const per = unit.indexOf(PER_SEPARATOR);

  return per >= 0 && SANCTIONED_UNITS.includes(unit.slice(0, per)) && SANCTIONED_UNITS.includes(unit.slice(per + PER_SEPARATOR.length));
}

function readUseGrouping(options: Options, fallback: Grouping): Grouping {
  const value = options.useGrouping;
  if (value === undefined) return fallback;
  if (value === true) return "always";
  if (!value) return false;
  const text = String(value);
  if (text === "true" || text === "false") return fallback;
  if (text !== "min2" && text !== "auto" && text !== "always") {
    throw new RangeError(`Value ${text} out of range for Intl.NumberFormat options property useGrouping`);
  }

  return text;
}

export function readNumberingSystem(options: Options): string | undefined {
  const numberingSystem = stringOption(options, "numberingSystem", null, undefined);
  if (numberingSystem !== undefined && !isTypeSequence(numberingSystem)) {
    throw new RangeError(`Invalid numberingSystem: ${numberingSystem}`);
  }

  return numberingSystem;
}

function readCurrency(options: Options, style: Style): string | undefined {
  const currency = stringOption(options, "currency", null, undefined);
  if (currency === undefined) {
    if (style === "currency") throw new TypeError("Currency code is required with currency style.");
  } else if (!CURRENCY_CODE.test(currency)) {
    throw new RangeError(`Invalid currency code : ${currency}`);
  }

  return currency;
}

function readUnit(options: Options, style: Style): string | undefined {
  const unit = stringOption(options, "unit", null, undefined);
  if (unit === undefined) {
    if (style === "unit") throw new TypeError("Unit is required with unit style.");
  } else if (!isWellFormedUnit(unit)) {
    throw new RangeError(`Invalid unit argument for Intl.NumberFormat() '${unit}'`);
  }

  return unit;
}

function readStyle(options: Options): StyleSpec {
  const style = stringOption(options, "style", STYLES, "decimal");
  const currency = readCurrency(options, style);
  const currencyDisplay = stringOption(options, "currencyDisplay", CURRENCY_DISPLAYS, "symbol");
  const currencySign = stringOption(options, "currencySign", CURRENCY_SIGNS, "standard");
  const unit = readUnit(options, style);
  const unitDisplay = stringOption(options, "unitDisplay", UNIT_DISPLAYS, "short");

  switch (style) {
    case "currency":
      return {style, currency: (currency ?? "").toUpperCase(), currencyDisplay, currencySign};
    case "unit":
      return {style, unit: unit ?? "", unitDisplay};
    default:
      return {style};
  }
}

function usesCurrencyDigits(style: StyleSpec, notation: Notation): style is CurrencyStyleSpec {
  return style.style === "currency" && notation === "standard";
}

function defaultMaximumFractionDigits(style: StyleSpec, notation: Notation): number {
  if (usesCurrencyDigits(style, notation)) return CURRENCY_DIGITS[style.currency] ?? 2;

  return style.style === "percent" ? 0 : 3;
}

export function readNumberFormatSpec(options: Options, dataKey: string): NumberFormatSpec {
  const style = readStyle(options);
  const notation = stringOption(options, "notation", NOTATIONS, "standard");
  const fractionDigits = defaultMaximumFractionDigits(style, notation);
  const minimumFractionDigits = usesCurrencyDigits(style, notation) ? fractionDigits : 0;
  const digits = readDigitOptions(options, minimumFractionDigits, fractionDigits, notation);
  const compactDisplay = stringOption(options, "compactDisplay", COMPACT_DISPLAYS, "short");
  const useGrouping = readUseGrouping(options, notation === "compact" ? "min2" : "auto");
  const signDisplay = stringOption(options, "signDisplay", SIGN_DISPLAYS, "auto");

  return {...style, dataKey, notation, compactDisplay, signDisplay, useGrouping, digits};
}
