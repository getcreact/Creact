import {existsSync, readFileSync, writeFileSync} from "node:fs";
import {LOCALES} from "../codegen.ts";
import {verifyCombos} from "./combos.ts";
import {dateTimeGlue, styleData} from "./glue.ts";
import {isZoneOnlyKey} from "./keys.ts";
import {dayPeriodNames, localeNames} from "./names.ts";
import {keyTemplate, twoDigitExceptions} from "./patterns.ts";
import {rangeData} from "./ranges.ts";
import {relativeTime} from "./relative-time.ts";
import {template} from "./template.ts";
import type {LocaleDateData, Names, PatternKey, WidthLists} from "./types.ts";
import {gmtData, zoneNames} from "./zone-names.ts";

function verifyDayPeriodAlone(locale: string, names: Names): void {
  const alone = template(locale, {dayPeriod: "short"}, names, {});
  if (alone !== "B") throw new Error(`dayPeriod alone ${locale}: ${alone}`);
}

function dayPeriods(locale: string): WidthLists {
  return {long: dayPeriodNames(locale, "long"), short: dayPeriodNames(locale, "short"), narrow: dayPeriodNames(locale, "narrow")};
}

function localeDateData(locale: string, keys: readonly PatternKey[]): LocaleDateData {
  const nm = localeNames(locale);
  const pats = keys.map((key) => (isZoneOnlyKey(key.key) ? "z" : keyTemplate(locale, key, nm)));
  const twoDigit = twoDigitExceptions(locale, keys, pats, nm);
  verifyDayPeriodAlone(locale, nm);
  const zones = zoneNames(locale);

  return {
    nm,
    pats,
    glue: dateTimeGlue(locale, nm),
    ...styleData(locale, nm),
    dayPeriods: dayPeriods(locale),
    gmt: gmtData(locale),
    utc: zones.utc,
    mz: zones.mz,
    range: rangeData(locale),
    twoDigit,
    rel: relativeTime(locale),
  };
}

function readCache(cachePath: string | undefined): Record<string, LocaleDateData> {
  return cachePath && existsSync(cachePath) ? JSON.parse(readFileSync(cachePath, "utf8")) : {};
}

export function collectLocaleData(keys: readonly PatternKey[], cachePath: string | undefined, report: string[]): Record<string, LocaleDateData> {
  const collected = readCache(cachePath);
  for (const locale of LOCALES) {
    if (collected[locale]) continue;
    const data = localeDateData(locale, keys);
    collected[locale] = data;
    const combos = verifyCombos(locale, keys, data);
    if (combos.bad) report.push(`${locale}: ${combos.bad} combo mismatches, e.g. ${combos.samples.join(" ; ")}`);
  }
  if (cachePath) writeFileSync(cachePath, JSON.stringify(collected), "utf8");

  return collected;
}
