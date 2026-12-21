import {intlSource, stringConst} from "../codegen.ts";
import type {IntlFile} from "../types.ts";
import {likelyLanguages, likelyRegions, likelyScripts, regionExceptions, scriptExceptions, undScriptRegionLanguages} from "./likely.ts";
import {hourCycleExceptions, regionHourCycles, regionInfos} from "./regions.ts";
import {knownLanguages, knownRegions, knownScripts, namedScripts, regionAliases, rtlScripts} from "./subtags.ts";

const OUT = intlSource("data/locale-info.ts");

function recordConst(name: string, record: Readonly<Record<string, string>>): string {
  return `export const ${name}: Readonly<Record<string, string>> = ${JSON.stringify(record)};`;
}

function wordsConst(name: string, words: readonly string[]): string {
  return stringConst(name, words.join(" "));
}

export default function localeInfoFiles(): IntlFile[] {
  const languages = knownLanguages();
  const regions = knownRegions();
  const named = namedScripts();
  const scripts = knownScripts(named, languages);
  const hourCycles = regionHourCycles(languages, regions);
  const consts = [
    wordsConst("REGION_ALIASES", regionAliases()),
    recordConst("LIKELY_LANGUAGES", likelyLanguages(languages)),
    recordConst("LIKELY_REGIONS", likelyRegions(regions)),
    wordsConst("LIKELY_SCRIPTS", likelyScripts(scripts)),
    wordsConst("LIKELY_SCRIPT_REGION_LANGUAGES", undScriptRegionLanguages(scripts, regions)),
    wordsConst("LIKELY_LANGUAGE_REGION_SCRIPTS", scriptExceptions(languages, regions)),
    wordsConst("LIKELY_LANGUAGE_SCRIPT_REGIONS", regionExceptions(languages, scripts)),
    wordsConst("RTL_SCRIPTS", rtlScripts(named)),
    recordConst("REGION_INFO", regionInfos(regions, hourCycles)),
    wordsConst("LANGUAGE_REGION_HOUR_CYCLES", hourCycleExceptions(languages, regions, hourCycles)),
  ];
  const text = `${consts.join("\n\n")}\n`;
  console.error(`locale-info.ts: ${text.length} bytes; ${languages.length} languages, ${regions.length} regions, ${scripts.length} scripts`);

  return [{path: OUT, content: text, format: true}];
}
