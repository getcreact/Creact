import fail from "./fail.ts";
import {numberFormat} from "./parts.ts";
import {literal, toPattern, unitsAsLiterals} from "./pattern.ts";
import {pluralSamples, pluralSpec, sameSpec, singularName} from "./plurals.ts";
import type {LocaleUnits, PluralForms, Width} from "./types.ts";
import {ARG_TOKENS, UNITS, WIDTHS} from "./vocabulary.ts";

type PerNames = Pick<LocaleUnits, "simple" | "perPattern">;
type ModeledUnits = Omit<LocaleUnits, "compounds">;

interface PerPatterns {
  readonly candidates: Readonly<Record<string, string>>;
  readonly best: string;
}

function unitOptions(unit: string, width: Width): Intl.NumberFormatOptions {
  return {style: "unit", unit, unitDisplay: width, maximumFractionDigits: 1};
}

function unitSpec(locale: string, unit: string, width: Width): string {
  const where = `${locale} ${unit} ${width}`;
  const byCategory: PluralForms = new Map();
  for (const [category, value] of pluralSamples(locale)) {
    const parts = unitsAsLiterals(numberFormat(locale, unitOptions(unit, width)).formatToParts(value));
    byCategory.set(category, toPattern(parts, where, {signs: false, forbidden: ARG_TOKENS}));
  }

  return pluralSpec(byCategory, where);
}

export function unitSpecs(locale: string, unit: string): string[] {
  return WIDTHS.map((width) => unitSpec(locale, unit, width));
}

function applyPer(numeratorSpec: string, per: string): string {
  return numeratorSpec
    .split("|")
    .map((form, i) => (i === 0 ? per.replace("{0}", form) : form[0] + per.replace("{0}", form.slice(1))))
    .join("|");
}

function perCandidate(locale: string, denominator: string, width: Width, value: number): string {
  const numerator = denominator === "byte" ? "bit" : "byte";
  const result = numberFormat(locale, unitOptions(`${numerator}-per-${denominator}`, width)).format(value);
  const number = numberFormat(locale, unitOptions(numerator, width)).format(value);
  if (!result.includes(number)) fail(`per pattern without numerator in ${locale} ${numerator}-per-${denominator} ${width}: ${result}`);

  return result.replace(number, "{0}");
}

function mostCommon(counts: ReadonlyMap<string, number>, where: string): string {
  const [best] = [...counts].sort((a, b) => b[1] - a[1])[0] ?? fail(`no per pattern (${where})`);

  return best;
}

function perPatterns(locale: string, simple: Readonly<Record<string, string[]>>, width: Width, widthIndex: number): PerPatterns {
  const value = pluralSamples(locale).get("other") ?? fail(`no other plural sample in ${locale}`);
  const candidates: Record<string, string> = {};
  const counts = new Map<string, number>();
  for (const denominator of UNITS) {
    const candidate = perCandidate(locale, denominator, width, value);
    candidates[denominator] = candidate;
    const name = singularName(simple[denominator][widthIndex]);
    if (name && candidate.includes(name)) {
      const generic = candidate.replace(name, "{1}");
      counts.set(generic, (counts.get(generic) ?? 0) + 1);
    }
  }
  const best = mostCommon(counts, `${locale} per`);
  literal(best.replace("{0}", "").replace("{1}", ""), `${locale} per`, ARG_TOKENS);

  return {candidates, best};
}

function simpleUnits(locale: string): Record<string, string[]> {
  const simple: Record<string, string[]> = {};
  for (const unit of UNITS) simple[unit] = unitSpecs(locale, unit);

  return simple;
}

function genericPer({simple, perPattern}: PerNames, denominator: string, widthIndex: number): string {
  return perPattern[widthIndex].replace("{1}", singularName(simple[denominator][widthIndex]));
}

function perUnitOverrides(perByWidth: readonly PerPatterns[], names: PerNames): Record<string, string[]> {
  const perUnit: Record<string, string[]> = {};
  for (const denominator of UNITS) {
    const forms = perByWidth.map(({candidates}, widthIndex) => (candidates[denominator] === genericPer(names, denominator, widthIndex) ? "" : candidates[denominator]));
    if (forms.some((form) => form !== "")) perUnit[denominator] = forms;
  }

  return perUnit;
}

function modeledCompound(units: ModeledUnits, numerator: string, denominator: string): string[] {
  const {simple, perUnit} = units;

  return WIDTHS.map((_, widthIndex) =>
    numerator === "percent" && widthIndex > 0
      ? simple[numerator][widthIndex]
      : applyPer(simple[numerator][widthIndex], perUnit[denominator]?.[widthIndex] || genericPer(units, denominator, widthIndex)),
  );
}

function compoundOverrides(locale: string, units: ModeledUnits): Record<string, string[]> {
  const compounds: Record<string, string[]> = {};
  for (const numerator of UNITS) {
    for (const denominator of UNITS) {
      const unit = `${numerator}-per-${denominator}`;
      const specs = unitSpecs(locale, unit);
      const modeled = modeledCompound(units, numerator, denominator);
      if (specs.some((spec, i) => !sameSpec(spec, modeled[i], locale))) compounds[unit] = specs;
    }
  }

  return compounds;
}

export function localeUnits(locale: string): LocaleUnits {
  const simple = simpleUnits(locale);
  const perByWidth = WIDTHS.map((width, widthIndex) => perPatterns(locale, simple, width, widthIndex));
  const perPattern = perByWidth.map((per) => per.best);
  const perUnit = perUnitOverrides(perByWidth, {simple, perPattern});
  const units = {simple, perPattern, perUnit};

  return {...units, compounds: compoundOverrides(locale, units)};
}
