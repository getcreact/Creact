import {UNITS, WIDTHS} from "./constants.ts";
import type {RelativeTimeData, RelativeTimeEntry, Width} from "./types.ts";

const PLURAL_ORDER: readonly Intl.LDMLPluralRule[] = ["zero", "one", "two", "few", "many", "other"];
const SAMPLE_NUMBERS: readonly number[] = [0, 1, 2, 3, 4, 5, 6, 7, 11, 12, 21, 22, 25, 100, 101, 102, 1000000, 0.5, 1.5, 2.5];
const WORD_OFFSETS: readonly number[] = [-2, -1, 0, 1, 2];

function numericPattern(formatter: Intl.RelativeTimeFormat, value: number, unit: Intl.RelativeTimeFormatUnit): string {
  const parts = formatter.formatToParts(value, unit);
  const number = parts.findIndex((part) => part.type === "integer");

  return parts.map((part, i) => (part.type === "literal" ? part.value : i === number ? "{0}" : "")).join("");
}

function wordFor(formatter: Intl.RelativeTimeFormat, value: number, unit: Intl.RelativeTimeFormatUnit): string {
  const parts = formatter.formatToParts(value, unit);

  return parts.every((part) => part.type === "literal") ? parts.map((part) => part.value).join("") : "";
}

function relativeTimeEntry(locale: string, unit: Intl.RelativeTimeFormatUnit, style: Width, samples: readonly (number | undefined)[]): RelativeTimeEntry {
  const always = new Intl.RelativeTimeFormat(locale, {style, numeric: "always"});
  const auto = new Intl.RelativeTimeFormat(locale, {style, numeric: "auto"});
  const patternFor = (value: number | undefined) => (value === undefined ? "" : numericPattern(always, value, unit));

  return {
    future: samples.map(patternFor),
    past: samples.map((value) => patternFor(value === undefined ? undefined : -value)),
    words: WORD_OFFSETS.map((value) => wordFor(auto, value, unit)),
  };
}

export function relativeTime(locale: string): RelativeTimeData {
  const rules = new Intl.PluralRules(locale);
  const categories = rules.resolvedOptions().pluralCategories;
  const order = PLURAL_ORDER.filter((category) => categories.includes(category));
  const samples = order.map((category) => SAMPLE_NUMBERS.find((value) => rules.select(value) === category));
  const rt: Record<string, RelativeTimeEntry> = {};
  for (const unit of UNITS) for (const style of WIDTHS) rt[`${unit}-${style}`] = relativeTimeEntry(locale, unit, style, samples);

  return {order, rt};
}
