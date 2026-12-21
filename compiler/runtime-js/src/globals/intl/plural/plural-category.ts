import {decimalDigits, decimalFromString, toDecimal} from "../number/decimal.js";
import {DEFAULT_DIGITS} from "../number/digit-options.js";
import {roundNumeric} from "../number/digit-rounding.js";
import type {CrDecimal, CrDigitOptions} from "../number/types.js";
import {rulesFor} from "./plural-rule-tables.js";
import type {CrPluralCategory, CrPluralType, Operands, Rule} from "./types.js";

const ORDER: readonly CrPluralCategory[] = ["zero", "one", "two", "few", "many", "other"];

const TRAILING_ZEROS = /0+$/;

function readOperands(integer: string, fraction: string, exponent: number): Operands {
  const significantFraction = fraction.replace(TRAILING_ZEROS, "");
  const integerValue = Number(integer);

  return {
    n: significantFraction === "" ? integerValue : Number.NaN,
    i: integerValue,
    iMillion: Number(integer.slice(-6)),
    v: fraction.length,
    t: significantFraction === "" ? 0 : Number(significantFraction),
    e: exponent,
  };
}

const VISIBLE_FRACTION = /\.(\d*)(?:[eE]([+-]?\d+))?\s*$/;

function visibleFractionDigits(text: string): number {
  const match = VISIBLE_FRACTION.exec(text);

  return match ? Math.max(0, (match[1] ?? "").length - Number(match[2] ?? 0)) : 0;
}

function stringOperands(text: string, exponent: number): Operands | null {
  const decimal = decimalFromString(text);
  if (typeof decimal === "number") return null;
  const {integer, fraction} = decimalDigits(decimal, visibleFractionDigits(text));

  return readOperands(integer, fraction, exponent);
}

export function categoryOfRounded(rule: Rule, value: CrDecimal, fractionDigits: number, exponent: number): CrPluralCategory {
  const {integer, fraction} = decimalDigits(value, fractionDigits);

  return rule(readOperands(integer, fraction, exponent));
}

export function categoryOfNumber(rule: Rule, x: number, digits: CrDigitOptions, exponent: number): CrPluralCategory {
  const decimal = toDecimal(x);
  if (typeof decimal === "number") return "other";
  const {value, fractionDigits} = roundNumeric(decimal, digits);

  return categoryOfRounded(rule, value, fractionDigits, exponent);
}

interface CrPluralCategoryOptions {
  minimumFractionDigits?: number;
  maximumFractionDigits?: number;
  exponent?: number;
}

function fractionDigitOptions(options: CrPluralCategoryOptions | undefined): CrDigitOptions {
  if (options?.minimumFractionDigits === undefined && options?.maximumFractionDigits === undefined) {
    return DEFAULT_DIGITS;
  }
  const minimumFractionDigits = options.minimumFractionDigits ?? 0;
  const maximumFractionDigits = Math.max(minimumFractionDigits, options.maximumFractionDigits ?? 3);

  return {...DEFAULT_DIGITS, minimumFractionDigits, maximumFractionDigits};
}

export function pluralCategory(language: string, n: number | string, type: CrPluralType = "cardinal", options?: CrPluralCategoryOptions): CrPluralCategory {
  const rule = rulesFor(language, type);
  const exponent = options?.exponent ?? 0;

  if (typeof n === "string") {
    const operands = stringOperands(n, exponent);

    return operands ? rule(operands) : "other";
  }

  return categoryOfNumber(rule, n, fractionDigitOptions(options), exponent);
}

export function pluralCategoryOfDecimal(language: string, value: CrDecimal, fractionDigits: number, type: CrPluralType = "cardinal", exponent = 0): CrPluralCategory {
  return categoryOfRounded(rulesFor(language, type), value, fractionDigits, exponent);
}

const SAMPLES: readonly string[] = [..."0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 20 21 22 23 25 80 100 101 102 103 111 800 1000000".split(" "), "0.5", "1.0", "1.5", "2.5"];

export function pluralCategories(language: string, type: CrPluralType = "cardinal"): CrPluralCategory[] {
  const rule = rulesFor(language, type);
  const seen = new Set<CrPluralCategory>();
  for (const sample of SAMPLES) {
    const operands = stringOperands(sample, 0);
    if (operands) seen.add(rule(operands));
  }
  seen.add(rule(readOperands("1", "", 6)));

  return ORDER.filter((category) => seen.has(category));
}
