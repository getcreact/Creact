import fail from "./fail.ts";
import type {PluralForms} from "./types.ts";
import {CATEGORY_LETTER} from "./vocabulary.ts";

const SAMPLE_CANDIDATES = [...Array.from({length: 121}, (_, i) => i), ...Array.from({length: 31}, (_, i) => i + 0.5), 1000000];

const samplesByLocale = new Map<string, ReadonlyMap<string, number>>();

function collectSamples(locale: string): ReadonlyMap<string, number> {
  const rules = new Intl.PluralRules(locale);
  const samples = new Map<string, number>();
  for (const value of SAMPLE_CANDIDATES) {
    const category = rules.select(value);
    if (!samples.has(category)) samples.set(category, value);
  }

  return samples;
}

export function pluralSamples(locale: string): ReadonlyMap<string, number> {
  const cached = samplesByLocale.get(locale);
  if (cached) return cached;
  const samples = collectSamples(locale);
  samplesByLocale.set(locale, samples);

  return samples;
}

export function pluralSpec(byCategory: PluralForms, where: string): string {
  const other = byCategory.get("other") ?? fail(`no other form (${where})`);
  let spec = other;
  for (const [category, pattern] of byCategory) {
    if (category === "other" || pattern === other) continue;
    spec += `|${CATEGORY_LETTER[category] ?? category}${pattern}`;
  }

  return spec;
}

export function pickForm(spec: string, category: string): string {
  const [first = "", ...tagged] = spec.split("|");
  const letter = CATEGORY_LETTER[category];

  return tagged.find((form) => form[0] === letter)?.slice(1) ?? first;
}

export function singularName(spec: string): string {
  return pickForm(spec, "one").replace("{0}", "").trim();
}

export function sameSpec(a: string, b: string, locale: string): boolean {
  return [...pluralSamples(locale).keys()].every((category) => pickForm(a, category) === pickForm(b, category));
}
