import {canonicalLocales, formatLocale} from "./canonical.js";
import {DATA_LANGUAGES, dataKeyFor, FALLBACK_LOCALE, languageOf, partsOfDataKey} from "./data-locales.js";
import {defaultLocaleParts} from "./host-default.js";
import type {CrLocaleParts, CrResolvedLocale} from "./types.js";

function speaksDataLanguage(requested: CrLocaleParts, dataLanguage: string): boolean {
  return requested.language === dataLanguage || DATA_LANGUAGES[requested.language] === dataLanguage;
}

function reportedParts(dataKey: string, requested: CrLocaleParts): CrLocaleParts {
  if (!speaksDataLanguage(requested, languageOf(dataKey))) return partsOfDataKey(dataKey);

  return {...requested, variants: [], attributes: [], unicode: {}, other: []};
}

function relevantKeywords(unicode: Readonly<Record<string, string>>, relevantKeys: readonly string[]): Record<string, string> {
  const relevant: Record<string, string> = {};
  for (const key of relevantKeys) {
    const value = unicode[key];
    if (value !== undefined) relevant[key] = value;
  }

  return relevant;
}

function resolved(dataKey: string, relevantKeys: readonly string[], requested: CrLocaleParts): CrResolvedLocale {
  const unicode = relevantKeywords(requested.unicode, relevantKeys);
  const parts = {...reportedParts(dataKey, requested), unicode: {...unicode}};

  return {locale: formatLocale(parts), parts, dataKey, language: languageOf(dataKey), unicode};
}

export function resolveLocale(locales: unknown, relevantKeys: readonly string[] = []): CrResolvedLocale {
  for (const {parts} of canonicalLocales(locales)) {
    const dataKey = dataKeyFor(parts);
    if (dataKey) return resolved(dataKey, relevantKeys, parts);
  }

  const fallback = defaultLocaleParts();

  return resolved(dataKeyFor(fallback) ?? FALLBACK_LOCALE, relevantKeys, fallback);
}

export function supportedLocalesOf(locales: unknown): string[] {
  return canonicalLocales(locales)
    .filter((locale) => dataKeyFor(locale.parts) !== null)
    .map((locale) => locale.tag);
}
