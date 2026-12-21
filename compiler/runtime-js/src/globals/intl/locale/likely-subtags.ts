import {
  LANGUAGE_REGION_HOUR_CYCLES,
  LIKELY_LANGUAGE_REGION_SCRIPTS,
  LIKELY_LANGUAGE_SCRIPT_REGIONS,
  LIKELY_LANGUAGES,
  LIKELY_REGIONS,
  LIKELY_SCRIPT_REGION_LANGUAGES,
  LIKELY_SCRIPTS,
  REGION_INFO,
  RTL_SCRIPTS,
} from "../data/locale-info.js";
import type {CrLocaleParts} from "./types.js";

type CrPair = readonly [string, string];

interface CrLikelyTables {
  readonly languages: ReadonlyMap<string, CrPair>;
  readonly regions: ReadonlyMap<string, CrPair>;
  readonly scripts: ReadonlyMap<string, CrPair>;
  readonly languageRegionScripts: ReadonlyMap<string, string>;
  readonly languageScriptRegions: ReadonlyMap<string, string>;
  readonly scriptRegionLanguages: ReadonlyMap<string, string>;
}

interface CrRegionPreferences {
  readonly hourCycle: string;
  readonly firstDay: number;
  readonly weekend: number[];
}

const UNKNOWN_REGION = "ZZ";
const UNKNOWN_SCRIPT = "Zzzz";
const LIKELY_FOR_UNKNOWN_REGION: CrPair = ["en", "Latn"];
const LIKELY_FOR_UNKNOWN_SCRIPT: CrPair = ["en", "US"];
const DEFAULT_REGION_INFO = "h23 1 67";

let cachedTables: CrLikelyTables | null = null;
let regionInfos: ReadonlyMap<string, string> | null = null;
let hourCycleOverrides: ReadonlyMap<string, string> | null = null;

function splitLast(item: string): CrPair {
  const at = item.lastIndexOf("-");

  return [item.slice(0, at), item.slice(at + 1)];
}

function splitFirst(item: string): CrPair {
  const at = item.indexOf("-");

  return [item.slice(0, at), item.slice(at + 1)];
}

function words(list: string): string[] {
  return list === "" ? [] : list.split(" ");
}

function groupedPairs(groups: Readonly<Record<string, string>>, pairOf: (key: string, item: string) => readonly [string, CrPair]): Map<string, CrPair> {
  const out = new Map<string, CrPair>();
  for (const [key, list] of Object.entries(groups)) {
    for (const item of words(list)) out.set(...pairOf(key, item));
  }

  return out;
}

function suffixMap(list: string): Map<string, string> {
  return new Map(words(list).map(splitLast));
}

function languageEntry(script: string, item: string): readonly [string, CrPair] {
  const [language, region] = splitFirst(item);

  return [language, [script, region]];
}

function regionEntry(languageScript: string, region: string): readonly [string, CrPair] {
  return [region, splitFirst(languageScript)];
}

function scriptEntry(item: string): readonly [string, CrPair] {
  const [script, languageRegion] = splitFirst(item);

  return [script, splitFirst(languageRegion)];
}

function likelyTables(): CrLikelyTables {
  cachedTables ??= {
    languages: groupedPairs(LIKELY_LANGUAGES, languageEntry),
    regions: groupedPairs(LIKELY_REGIONS, regionEntry),
    scripts: new Map(words(LIKELY_SCRIPTS).map(scriptEntry)),
    languageRegionScripts: suffixMap(LIKELY_LANGUAGE_REGION_SCRIPTS),
    languageScriptRegions: suffixMap(LIKELY_LANGUAGE_SCRIPT_REGIONS),
    scriptRegionLanguages: suffixMap(LIKELY_SCRIPT_REGION_LANGUAGES),
  };

  return cachedTables;
}

function knownRegion(region: string | undefined): string | undefined {
  return region === UNKNOWN_REGION ? undefined : region;
}

function knownScript(script: string | undefined): string | undefined {
  return script === UNKNOWN_SCRIPT ? undefined : script;
}

function likelyForLanguage(tables: CrLikelyTables, language: string, script: string | undefined, region: string | undefined): CrPair | null {
  const base = tables.languages.get(language);
  if (!base) return null;
  const regionScript = region ? tables.languageRegionScripts.get(`${language}-${region}`) : undefined;
  const scriptRegion = script ? tables.languageScriptRegions.get(`${language}-${script}`) : undefined;

  return [script ?? regionScript ?? base[0], region ?? scriptRegion ?? base[1]];
}

function undLanguageFor(tables: CrLikelyTables, script: string, region: string): string {
  const exception = tables.scriptRegionLanguages.get(`${script}-${region}`);
  if (exception) return exception;
  const [regionLanguage, regionScript] = tables.regions.get(region) ?? LIKELY_FOR_UNKNOWN_REGION;
  const scriptLikely = tables.scripts.get(script);

  return scriptLikely && regionScript !== script ? scriptLikely[0] : regionLanguage;
}

function likelyForUnd(tables: CrLikelyTables, script: string | undefined, region: string | undefined): readonly [string, string, string] {
  if (script && region) return [undLanguageFor(tables, script, region), script, region];
  if (region) return [...(tables.regions.get(region) ?? LIKELY_FOR_UNKNOWN_REGION), region];
  const [language, likelyRegion] = (script && tables.scripts.get(script)) || LIKELY_FOR_UNKNOWN_SCRIPT;

  return [language, script ?? LIKELY_FOR_UNKNOWN_REGION[1], likelyRegion];
}

export function addLikelySubtags(parts: CrLocaleParts): CrLocaleParts {
  const tables = likelyTables();
  const script = knownScript(parts.script);
  const region = knownRegion(parts.region);
  if (parts.language === "und") {
    const [language, likelyScript, likelyRegion] = likelyForUnd(tables, script, region);

    return {...parts, language, script: likelyScript, region: likelyRegion};
  }
  const likely = likelyForLanguage(tables, parts.language, script, region);

  return likely ? {...parts, script: likely[0], region: likely[1]} : {...parts};
}

function regionInfoTable(): ReadonlyMap<string, string> {
  regionInfos ??= new Map(Object.entries(REGION_INFO).flatMap(([info, list]) => words(list).map((region) => [region, info] as const)));

  return regionInfos;
}

function hourCycleOverride(language: string, region: string): string | undefined {
  hourCycleOverrides ??= suffixMap(LANGUAGE_REGION_HOUR_CYCLES);

  return hourCycleOverrides.get(`${language}-${region}`);
}

export function isRightToLeft(parts: CrLocaleParts): boolean {
  const script = addLikelySubtags(parts).script;

  return script !== undefined && words(RTL_SCRIPTS).includes(script);
}

export function regionPreferences(parts: CrLocaleParts): CrRegionPreferences {
  const likely = addLikelySubtags(parts);
  const region = parts.region ?? likely.region ?? "";
  const [hourCycle, firstDay, weekend] = (regionInfoTable().get(region) ?? DEFAULT_REGION_INFO).split(" ") as [string, string, string];

  return {
    hourCycle: hourCycleOverride(likely.language, region) ?? hourCycle,
    firstDay: Number(firstDay),
    weekend: [...weekend].map(Number),
  };
}
