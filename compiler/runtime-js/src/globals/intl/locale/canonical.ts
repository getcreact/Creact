import {REGION_ALIASES} from "../data/locale-info.js";
import {parseLocale} from "./parse.js";
import type {CrCanonicalLocale, CrLocaleParts} from "./types.js";

const LANGUAGE_ALIASES: Readonly<Record<string, string>> = {
  iw: "he",
  in: "id",
  ji: "yi",
  tl: "fil",
  mo: "ro",
  cmn: "zh",
  aar: "aa",
};

const REGION_ALIAS_TARGETS: ReadonlyMap<string, string> = new Map(REGION_ALIASES.split(" ").map((pair) => pair.split("-") as [string, string]));

function isPrivateUse(extension: string): boolean {
  return extension.startsWith("x-");
}

export function formatLocale(parts: CrLocaleParts, withExtensions = true): string {
  let tag = parts.language;
  if (parts.script) tag += `-${parts.script}`;
  if (parts.region) tag += `-${parts.region}`;
  for (const variant of parts.variants) tag += `-${variant}`;
  if (!withExtensions) return tag;

  const extensions = parts.other.filter((extension) => !isPrivateUse(extension));
  const keywords = Object.entries(parts.unicode)
    .sort(([first], [second]) => (first < second ? -1 : first > second ? 1 : 0))
    .map(([key, value]) => (value === "true" ? key : `${key}-${value}`));
  const unicode = [...parts.attributes, ...keywords];
  if (unicode.length) extensions.push(`u-${unicode.join("-")}`);
  const privateUse = parts.other.filter(isPrivateUse);

  return [tag, ...extensions.sort(), ...privateUse].join("-");
}

function canonicalLanguage(language: string): string {
  if (language === "sh") return "sr";

  return LANGUAGE_ALIASES[language] ?? language;
}

export function canonicalizeParts(parts: CrLocaleParts): CrLocaleParts {
  const canonical: CrLocaleParts = {...parts, language: canonicalLanguage(parts.language)};
  if (parts.language === "sh") canonical.script ??= "Latn";
  if (parts.region) canonical.region = REGION_ALIAS_TARGETS.get(parts.region) ?? parts.region;

  return canonical;
}

function isSingleLocale(locales: unknown): boolean {
  return typeof locales === "string" || (typeof locales === "object" && locales !== null && !Array.isArray(locales) && "baseName" in locales);
}

function canonicalPartsOf(item: unknown): CrLocaleParts {
  if (typeof item !== "string" && (typeof item !== "object" || item === null)) {
    throw new TypeError("Intl: locale list entries must be strings or Intl.Locale objects");
  }
  const tag = String(item);
  const parts = parseLocale(tag);
  if (!parts) throw new RangeError(`Incorrect locale information provided: ${tag}`);

  return canonicalizeParts(parts);
}

export function canonicalLocales(locales: unknown): CrCanonicalLocale[] {
  if (locales === undefined) return [];

  const list = isSingleLocale(locales) ? [locales] : Array.from(locales as ArrayLike<unknown>);
  const seen = new Set<string>();
  const out: CrCanonicalLocale[] = [];
  for (const item of list) {
    const parts = canonicalPartsOf(item);
    const tag = formatLocale(parts);
    if (seen.has(tag)) continue;
    seen.add(tag);
    out.push({tag, parts});
  }

  return out;
}

export function canonicalizeLocaleList(locales: unknown): string[] {
  return canonicalLocales(locales).map((locale) => locale.tag);
}
