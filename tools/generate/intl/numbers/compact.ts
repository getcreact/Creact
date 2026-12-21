import fail from "./fail.ts";
import {hasPart, numberFormat} from "./parts.ts";
import {toPattern} from "./pattern.ts";
import {pluralSpec} from "./plurals.ts";
import type {PluralForms} from "./types.ts";
import {CORE, ROMANCE} from "./vocabulary.ts";

const MANTISSAS = [1, 2, 3, 4, 5, 7, 1.5, 2.5, 1.1, 1.2, 2.1, 11, 12, 21, 22, 25, 15, 11.5, 22.5, 101, 102, 105, 111, 122, 125, 101.5];
const EXTRA_MANTISSAS = [1, 2, 3, 5, 11, 12, 21, 22, 25, 1.5];
const SMALLEST_MAGNITUDE = 3;
const LARGEST_MAGNITUDE = 20;

function fractionLength(shown: string): number {
  return shown.split(".")[1]?.length ?? 0;
}

function compactCategory(locale: string, shown: string, exponent: number): string {
  const fraction = fractionLength(shown);
  const category = new Intl.PluralRules(locale, {minimumFractionDigits: fraction, maximumFractionDigits: fraction}).select(Number(shown));
  const romance = ROMANCE.includes(locale.split("-")[0] ?? locale);

  return romance && exponent > 5 && category === "other" ? "many" : category;
}

function shownDigits(parts: readonly Intl.NumberFormatPart[]): string {
  return parts
    .filter((part) => part.type === "integer" || part.type === "fraction" || part.type === "decimal")
    .map((part) => (part.type === "decimal" ? "." : part.value))
    .join("");
}

function compactIntegerDigits(parts: readonly Intl.NumberFormatPart[]): number {
  return parts
    .filter((part) => part.type === "integer" || part.type === "group")
    .map((part) => part.value)
    .join("")
    .replace(/\D/g, "").length;
}

function mantissaCandidates(low: number): number[] {
  return [...MANTISSAS, ...MANTISSAS.map((mantissa) => mantissa * low), ...EXTRA_MANTISSAS.map((mantissa) => low + mantissa)].filter((mantissa) => mantissa >= low && mantissa < low * 10);
}

function collectCompactForms(locale: string, options: Intl.NumberFormatOptions, integerDigits: number, exponent: number, where: string): PluralForms {
  const byCategory: PluralForms = new Map();
  for (const mantissa of mantissaCandidates(10 ** (integerDigits - 1))) {
    const value = Math.round(mantissa * 10 ** exponent);
    const parts = numberFormat(locale, {...options, maximumFractionDigits: 2}).formatToParts(value);
    const shown = shownDigits(parts);
    if (shown !== "" && Number(shown) * 10 ** exponent !== value) continue;
    const pattern = toPattern(parts, where, {compact: true, signs: false}).replace(CORE, "0".repeat(integerDigits));
    const category = shown === "1" || shown === "" ? "1" : compactCategory(locale, shown, exponent);
    const seen = byCategory.get(category);
    if (seen !== undefined && seen !== pattern) fail(`conflicting compact forms ${seen} / ${pattern} (${where}, ${category})`);
    byCategory.set(category, pattern);
  }

  return byCategory;
}

function foldExplicitOne(byCategory: PluralForms, locale: string, exponent: number): void {
  const explicit = byCategory.get("1");
  if (explicit === undefined) return;
  const oneCategory = compactCategory(locale, "1", exponent);
  if (!byCategory.has(oneCategory)) byCategory.set(oneCategory, explicit);
  if (byCategory.get(oneCategory) === explicit) byCategory.delete("1");
}

function ensureOtherForm(byCategory: PluralForms, where: string): void {
  if (byCategory.has("other")) return;
  byCategory.set("other", byCategory.get("many") ?? byCategory.get("one") ?? fail(`no forms (${where})`));
}

function compactMagnitude(locale: string, options: Intl.NumberFormatOptions, magnitude: number): string {
  const sampleParts = numberFormat(locale, options).formatToParts(2 * 10 ** magnitude);
  if (!hasPart(sampleParts, "compact")) return "";
  const integerDigits = compactIntegerDigits(sampleParts);
  const exponent = magnitude - (integerDigits - 1);
  const where = `${locale} compact ${JSON.stringify(options)} 1e${magnitude}`;
  const byCategory = collectCompactForms(locale, options, integerDigits, exponent, where);
  foldExplicitOne(byCategory, locale, exponent);
  ensureOtherForm(byCategory, where);

  return pluralSpec(byCategory, where);
}

export default function compactSpecs(locale: string, options: Intl.NumberFormatOptions): string[] {
  const specs: string[] = [];
  for (let magnitude = SMALLEST_MAGNITUDE; magnitude <= LARGEST_MAGNITUDE; magnitude++) specs.push(compactMagnitude(locale, options, magnitude));

  return specs;
}
