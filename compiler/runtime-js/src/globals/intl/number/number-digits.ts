import {decimalDigits, magnitudeOf, shiftDecimal} from "./decimal.js";
import {roundNumeric} from "./digit-rounding.js";
import {pickForm} from "./number-locale.js";
import type {CrDecimal, CrRounded, NumberLayout, NumberScaling, Scaled} from "./types.js";
import type {Part} from "../types.js";
import {pluralCategoryOfDecimal} from "../plural/plural-category.js";

const SMALLEST_COMPACT_MAGNITUDE = 3;

function groupInteger(integer: string, layout: NumberLayout): Part[] {
  const sizes = layout.grouping;
  if (!sizes || integer.length < sizes.primary + sizes.min) return [{type: "integer", value: integer}];

  const restLength = integer.length - sizes.primary;
  let at = restLength % sizes.secondary || sizes.secondary;
  const out: Part[] = [{type: "integer", value: integer.slice(0, at)}];
  for (; at < restLength; at += sizes.secondary) {
    out.push({type: "group", value: layout.group});
    out.push({type: "integer", value: integer.slice(at, at + sizes.secondary)});
  }
  out.push({type: "group", value: layout.group});
  out.push({type: "integer", value: integer.slice(restLength)});

  return out;
}

export function digitParts(layout: NumberLayout, {value, fractionDigits}: CrRounded): Part[] {
  const {integer, fraction} = decimalDigits(value, fractionDigits);
  const parts = groupInteger(integer.padStart(layout.digits.minimumIntegerDigits, "0"), layout);
  if (fraction) {
    parts.push({type: "decimal", value: layout.decimal});
    parts.push({type: "fraction", value: fraction});
  }

  return parts;
}

function compactMagnitude(table: readonly string[], magnitude: number): number {
  return Math.min(magnitude, table.length + SMALLEST_COMPACT_MAGNITUDE - 1);
}

function compactSpec(table: readonly string[], magnitude: number): string {
  return table[compactMagnitude(table, magnitude) - SMALLEST_COMPACT_MAGNITUDE] ?? "";
}

function compactExponent(table: readonly string[], magnitude: number): number {
  const spec = compactSpec(table, magnitude);
  if (!spec) return 0;
  const zeros = /0+/.exec(spec)?.[0].length ?? 1;

  return compactMagnitude(table, magnitude) - zeros + 1;
}

function exponentFor(layout: NumberScaling, magnitude: number): number {
  switch (layout.notation) {
    case "scientific":
      return magnitude;
    case "engineering":
      return Math.floor(magnitude / 3) * 3;
    case "compact":
      return compactExponent(layout.compactTable, magnitude);
    case "standard":
      return 0;
  }
}

export function roundScaled(layout: NumberScaling, x: CrDecimal): Scaled {
  if (layout.notation === "standard" || x.digits === "") {
    return {...roundNumeric(x, layout.digits), exponent: 0};
  }
  const magnitude = magnitudeOf(x);
  let exponent = exponentFor(layout, magnitude);
  let rounded = roundNumeric(shiftDecimal(x, -exponent), layout.digits);
  if (rounded.value.digits !== "" && magnitudeOf(rounded.value) !== magnitude - exponent) {
    exponent = exponentFor(layout, magnitude + 1);
    rounded = roundNumeric(shiftDecimal(x, -exponent), layout.digits);
  }

  return {...rounded, exponent};
}

export function compactForm(layout: NumberLayout, scaled: Scaled): string | undefined {
  if (layout.notation !== "compact" || scaled.exponent <= 0) return undefined;
  const spec = compactSpec(layout.compactTable, magnitudeOf(scaled.value) + scaled.exponent);
  if (!spec) return undefined;
  const category = pluralCategoryOfDecimal(layout.dataKey, scaled.value, scaled.fractionDigits, "cardinal", scaled.exponent);
  const exactlyOne = !scaled.value.negative && scaled.value.digits === "1" && scaled.value.exponent === 0;

  return pickForm(spec, category, exactlyOne);
}
