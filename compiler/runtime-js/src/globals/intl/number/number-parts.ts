import {shiftDecimal, toDecimal} from "./decimal.js";
import {compactForm, digitParts, roundScaled} from "./number-digits.js";
import {addCurrencySpacing, expandPattern, type PatternContext, retypeCompactText, signedPattern, signParts} from "./number-pattern.js";
import type {Affixes, CrDecimal, CrNumeric, Formatted, FormattedCore, NumberLayout, SignKind} from "./types.js";
import type {Part} from "../types.js";
import {pluralCategoryOfDecimal} from "../plural/plural-category.js";
import type {CrPluralCategory} from "../plural/types.js";

const NO_AFFIXES: Affixes = [[], []];

function isNegative(x: CrNumeric): boolean {
  return typeof x === "number" ? x < 0 : x.negative;
}

function isZeroOrNaN(x: CrNumeric): boolean {
  return typeof x === "number" ? Number.isNaN(x) : x.digits === "";
}

function signKind(layout: NumberLayout, x: CrNumeric): SignKind {
  const negative = isNegative(x);
  switch (layout.signDisplay) {
    case "never":
      return "";
    case "auto":
      return negative ? "-" : "";
    case "always":
      return negative ? "-" : "+";
    case "exceptZero":
      if (isZeroOrNaN(x)) return "";

      return negative ? "-" : "+";
    case "negative":
      return negative && (typeof x === "number" || x.digits !== "") ? "-" : "";
  }
}

function nonFiniteCore(layout: NumberLayout, x: number): FormattedCore {
  const {symbols} = layout.data;
  const core = [Number.isNaN(x) ? {type: "nan", value: symbols.nan} : {type: "infinity", value: symbols.infinity}];

  return {core, rounded: x, category: "other", hasExponent: false};
}

function exponentParts(layout: NumberLayout, exponent: number): Part[] {
  const {symbols} = layout.data;
  const parts: Part[] = [{type: "exponentSeparator", value: symbols.exponent}];
  if (exponent < 0) parts.push({type: "exponentMinusSign", value: symbols.exponentMinus});
  parts.push({type: "exponentInteger", value: String(Math.abs(exponent))});

  return parts;
}

function decimalCore(layout: NumberLayout, input: CrDecimal): FormattedCore {
  const x = layout.percentScaled ? shiftDecimal(input, 2) : input;
  const scaled = roundScaled(layout, x);
  const hasExponent = layout.notation === "scientific" || layout.notation === "engineering";
  const compact = compactForm(layout, scaled);
  const compactHasDigits = compact === undefined || compact.includes("0");
  const digits = hasExponent || compactHasDigits ? digitParts(layout, scaled) : [];
  const core = hasExponent ? [...digits, ...exponentParts(layout, scaled.exponent)] : digits;
  const fractionDigits = Math.max(0, scaled.fractionDigits - scaled.exponent);
  const category = pluralCategoryOfDecimal(layout.dataKey, shiftDecimal(scaled.value, scaled.exponent), fractionDigits, "cardinal", scaled.exponent);

  return {core, rounded: scaled.value, category, compact, hasExponent};
}

export function formatNumeric(layout: NumberLayout, x: CrNumeric, approximate = false): Formatted {
  const core = typeof x === "number" ? nonFiniteCore(layout, x) : decimalCore(layout, x);
  const kind = signKind(layout, core.rounded);
  const currencyCompact = layout.currencyCompact ? core.compact : undefined;
  const {pattern, signed} = signedPattern(currencyCompact ?? layout.pattern, kind, approximate);
  const context: PatternContext = {
    sign: signed ? signParts(layout, kind, approximate) : [],
    currency: layout.currency,
    percentType: layout.percentType,
    compact: currencyCompact === undefined ? (core.compact ?? "") : "",
  };
  const expanded = expandPattern(currencyCompact === undefined ? pattern : pattern.replace(/0+/, "{0}"), context);
  const middle = currencyCompact === undefined ? expanded : retypeCompactText(expanded);
  addCurrencySpacing(middle, core.core);

  return {...core, middle, outer: layout.outer};
}

export function mergeRangeLiterals<T extends Part & {source?: string}>(parts: readonly T[]): T[] {
  const out: T[] = [];
  for (const part of parts) {
    const last = out[out.length - 1];
    if (last?.type === "literal" && part.type === "literal") {
      const value = last.value + part.value;
      out[out.length - 1] = last.source === part.source ? {...last, value} : {...last, value, source: "shared"};
    } else {
      out.push(part);
    }
  }

  return out;
}

export function outerAffixes(formatted: Formatted, category: CrPluralCategory): Affixes {
  return formatted.outer?.(category) ?? NO_AFFIXES;
}

export function joinFormatted(formatted: Formatted): Part[] {
  const [outerPrefix, outerSuffix] = outerAffixes(formatted, formatted.category);
  const [middlePrefix, middleSuffix] = formatted.middle;

  return mergeRangeLiterals([...outerPrefix, ...middlePrefix, ...formatted.core, ...middleSuffix, ...outerSuffix]);
}

export function formatParts(layout: NumberLayout, value: unknown): Part[] {
  return joinFormatted(formatNumeric(layout, toDecimal(value)));
}
