import type {CrLocaleParts} from "./types.js";

export const DATA_LOCALES: readonly string[] = [
  "en-US",
  "en-GB",
  "en-AU",
  "en-CA",
  "en-IN",
  "en-IE",
  "en-NZ",
  "en-ZA",
  "nl-NL",
  "nl-BE",
  "de-DE",
  "de-AT",
  "de-CH",
  "fr-FR",
  "fr-BE",
  "fr-CA",
  "fr-CH",
  "es-ES",
  "es-MX",
  "es-US",
  "es-419",
  "it-IT",
  "it-CH",
  "pt-BR",
  "pt-PT",
  "sv-SE",
  "da-DK",
  "nb-NO",
  "fi-FI",
  "pl-PL",
  "cs-CZ",
  "tr-TR",
  "ru-RU",
  "uk-UA",
  "ja-JP",
  "zh-CN",
  "zh-TW",
  "zh-HK",
  "ko-KR",
];

const DATA_LOCALE_SET: ReadonlySet<string> = new Set(DATA_LOCALES);

export const FALLBACK_LOCALE = "en-US";

export const DATA_LANGUAGES: Readonly<Record<string, string>> = {no: "nb", nn: "nb"};

const SCRIPT_DEFAULTS: Readonly<Record<string, string>> = {
  "zh-Hans": "zh-CN",
  "zh-Hant": "zh-TW",
};

const HONG_KONG_STYLE_REGIONS: ReadonlySet<string> = new Set(["HK", "MO"]);

export const COLLATIONS: Readonly<Record<string, readonly string[]>> = {
  de: ["phonebk"],
  es: ["trad"],
  zh: ["unihan"],
};

const LATIN_AMERICA: ReadonlySet<string> = new Set(["AR", "BO", "BR", "BZ", "CL", "CO", "CR", "CU", "DO", "EC", "GT", "HN", "NI", "PA", "PE", "PR", "PY", "SV", "UY", "VE"]);

const US_STYLE_ENGLISH: ReadonlySet<string> = new Set(["US", "PH", "PR", "GU", "VI", "AS", "MP", "UM", "MH"]);

const EUROPEAN_PORTUGUESE: ReadonlySet<string> = new Set(["AO", "CH", "CV", "FR", "GQ", "GW", "LU", "MO", "MZ", "ST", "TL"]);

export function languageOf(tag: string): string {
  const dash = tag.indexOf("-");

  return dash < 0 ? tag : tag.slice(0, dash);
}

function firstTagPerLanguage(tags: readonly string[]): Map<string, string> {
  const byLanguage = new Map<string, string>();
  for (const tag of tags) {
    const language = languageOf(tag);
    if (!byLanguage.has(language)) byLanguage.set(language, tag);
  }

  return byLanguage;
}

const BY_LANGUAGE: ReadonlyMap<string, string> = firstTagPerLanguage(DATA_LOCALES);

function scriptDataKey(language: string, script?: string, region?: string): string | undefined {
  if (!script) return undefined;
  if (language === "zh" && script === "Hant" && region && HONG_KONG_STYLE_REGIONS.has(region)) {
    return "zh-HK";
  }

  return SCRIPT_DEFAULTS[`${language}-${script}`];
}

function parentDataKey(language: string, region: string): string | undefined {
  if (language === "en" && !US_STYLE_ENGLISH.has(region)) return "en-GB";
  if (language === "es" && LATIN_AMERICA.has(region)) return "es-419";
  if (language === "pt" && EUROPEAN_PORTUGUESE.has(region)) return "pt-PT";
  if (language === "zh" && region === "MO") return "zh-HK";

  return undefined;
}

function regionDataKey(language: string, region?: string): string | undefined {
  if (!region) return undefined;
  const exact = `${language}-${region}`;
  if (DATA_LOCALE_SET.has(exact)) return exact;

  return parentDataKey(language, region);
}

export function dataKeyFor(requested: CrLocaleParts): string | null {
  const language = DATA_LANGUAGES[requested.language] ?? requested.language;
  const {script, region} = requested;

  return scriptDataKey(language, script, region) ?? regionDataKey(language, region) ?? BY_LANGUAGE.get(language) ?? null;
}

export function partsOfDataKey(dataKey: string): CrLocaleParts {
  const [language, region] = dataKey.split("-") as [string, string | undefined];
  const parts: CrLocaleParts = {language, variants: [], attributes: [], unicode: {}, other: []};
  if (region) parts.region = region;

  return parts;
}

export function dataChain(dataKey: string): string[] {
  const languageDefault = BY_LANGUAGE.get(languageOf(dataKey));

  return languageDefault && languageDefault !== dataKey ? [dataKey, languageDefault] : [dataKey];
}
