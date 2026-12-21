import {isZoneOnlyKey} from "./keys.ts";
import {adjustWidths, skeletonOf} from "./skeleton.ts";
import type {Names, PatternKey, TwoDigitException, WidthLists} from "./types.ts";

type NumericField = "year" | "month" | "day" | "hour" | "minute" | "second";

const NUMERIC_FIELDS: readonly NumericField[] = ["year", "month", "day", "hour", "minute", "second"];

interface ShortTextField {
  readonly field: "month" | "weekday";
  readonly letters: RegExp;
  readonly format: WidthLists;
  readonly standalone: WidthLists;
}

function shortTextFields(names: Names): ShortTextField[] {
  return [
    {field: "month", letters: /[ML]{3}/g, format: names.monthFormat, standalone: names.monthStand},
    {field: "weekday", letters: /[Ec]{3}/g, format: names.dayFormat, standalone: names.dayStand},
  ];
}

export function keyTemplate(locale: string, key: PatternKey, names: Names): string {
  let pattern = skeletonOf(locale, key.options, names, key.prefer);
  for (const {field, letters, format, standalone} of shortTextFields(names)) {
    if (key.options[field] !== "short") continue;
    if (format.short.join() !== standalone.short.join()) continue;
    const narrow = skeletonOf(locale, {...key.options, [field]: "narrow"}, names, {...key.prefer, [field]: "narrow"});
    if (narrow.replace(letters, "_") === pattern.replace(letters, "_")) pattern = narrow;
  }

  return pattern;
}

function maskExceptions(locale: string, key: PatternKey, keyIndex: number, pattern: string, names: Names): TwoDigitException[] {
  const fields = NUMERIC_FIELDS.filter((field) => key.options[field] === "numeric");
  const exceptions: TwoDigitException[] = [];
  for (let mask = 1; mask < 1 << fields.length; mask++) {
    const options: Intl.DateTimeFormatOptions = {...key.options};
    const widths: Record<string, number> = {};
    let bits = 0;
    fields.forEach((field, i) => {
      const twoDigit = (mask >> i) & 1;
      if (twoDigit) {
        options[field] = "2-digit";
        bits |= 1 << NUMERIC_FIELDS.indexOf(field);
      }
      widths[field] = twoDigit ? 2 : 1;
    });
    const actual = skeletonOf(locale, options, names, key.prefer);
    if (actual !== adjustWidths(pattern, widths)) exceptions.push([keyIndex, bits, actual]);
  }

  return exceptions;
}

export function twoDigitExceptions(locale: string, keys: readonly PatternKey[], patterns: readonly string[], names: Names): TwoDigitException[] {
  return keys.flatMap((key, keyIndex) => {
    if (key.key.startsWith("h12B") || isZoneOnlyKey(key.key)) return [];

    return maskExceptions(locale, key, keyIndex, patterns[keyIndex] ?? "", names);
  });
}
