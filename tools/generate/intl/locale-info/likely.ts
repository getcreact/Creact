import {languageOf} from "../../../../compiler/runtime-js/src/globals/intl/locale/data-locales.ts";
import {type GroupedEntry, joinedGroups} from "./groups.ts";
import {maximized} from "./subtags.ts";

const DEFAULT_LIKELY_FOR_REGION = "en-Latn";
const DEFAULT_LIKELY_FOR_SCRIPT = "en-US";
const PROBE_REGION = "JP";

export function likelyLanguages(languages: readonly string[]): Record<string, string> {
  return joinedGroups(
    languages.map((language): GroupedEntry => {
      const max = maximized(language);

      return [max.script ?? "", `${language}-${max.region}`];
    }),
  );
}

function regionLikely(region: string): string {
  const max = maximized(`und-${region}`);

  return `${max.language}-${max.script}`;
}

export function likelyRegions(regions: readonly string[]): Record<string, string> {
  return joinedGroups(
    regions.flatMap((region): GroupedEntry[] => {
      const value = regionLikely(region);

      return value === DEFAULT_LIKELY_FOR_REGION ? [] : [[value, region]];
    }),
  );
}

function scriptLikely(script: string): string {
  const max = maximized(`und-${script}`);

  return `${max.language}-${max.region}`;
}

function hasScriptEntry(script: string): boolean {
  if (scriptLikely(script) !== DEFAULT_LIKELY_FOR_SCRIPT) return true;

  return maximized(`und-${script}-${PROBE_REGION}`).language !== languageOf(regionLikely(PROBE_REGION));
}

export function likelyScripts(scripts: readonly string[]): string[] {
  return scripts.filter(hasScriptEntry).map((script) => `${script}-${scriptLikely(script)}`);
}

function derivedUndLanguage(script: string, region: string): string {
  const [regionLanguage = "", regionScript] = regionLikely(region).split("-");
  const scriptWins = regionScript !== script && hasScriptEntry(script);

  return scriptWins ? languageOf(scriptLikely(script)) : regionLanguage;
}

export function undScriptRegionLanguages(scripts: readonly string[], regions: readonly string[]): string[] {
  return scripts.flatMap((script) =>
    regions.flatMap((region) => {
      const language = maximized(`und-${script}-${region}`).language;

      return language === derivedUndLanguage(script, region) ? [] : [`${script}-${region}-${language}`];
    }),
  );
}

export function scriptExceptions(languages: readonly string[], regions: readonly string[]): string[] {
  return languages.flatMap((language) => {
    const script = maximized(language).script;

    return regions.filter((region) => maximized(`${language}-${region}`).script !== script).map((region) => `${language}-${region}-${maximized(`${language}-${region}`).script}`);
  });
}

export function regionExceptions(languages: readonly string[], scripts: readonly string[]): string[] {
  return languages.flatMap((language) => {
    const {script, region} = maximized(language);

    return scripts
      .filter((other) => other !== script && maximized(`${language}-${other}`).region !== region)
      .map((other) => `${language}-${other}-${maximized(`${language}-${other}`).region}`);
  });
}
