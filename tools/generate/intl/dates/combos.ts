import {HOUR_CYCLES} from "./constants.ts";
import {applyGlue, glueIndex} from "./glue.ts";
import {skeletonOf} from "./skeleton.ts";
import type {LocaleDateData, PatternKey} from "./types.ts";

const MAX_SAMPLES = 40;

export interface ComboReport {
  readonly bad: number;
  readonly samples: readonly string[];
}

function textLetters(pattern: string): string {
  return pattern.replace(/[ML]{3}/g, "MMM").replace(/[Ec]{3}/g, "EEE");
}

function isPlainDateKey(key: PatternKey): boolean {
  return key.key.startsWith("d") && key.key[2] === "0";
}

function gluedPattern(dateKey: PatternKey, timeIndex: number, specialIndex: number | undefined, keyIndex: ReadonlyMap<string, number>, data: LocaleDateData): string {
  if (/^d[12]0000$/.test(dateKey.key) && specialIndex !== undefined) return data.pats[specialIndex] ?? "";

  return applyGlue(data.glue[glueIndex(dateKey.options)] ?? "", data.pats[keyIndex.get(dateKey.key) ?? -1] ?? "", data.pats[timeIndex] ?? "");
}

export function verifyCombos(locale: string, keys: readonly PatternKey[], data: LocaleDateData): ComboReport {
  const keyIndex = new Map(keys.map((key, i) => [key.key, i]));
  let bad = 0;
  const samples: string[] = [];
  for (const dateKey of keys.filter(isPlainDateKey))
    for (let timeFields = 1; timeFields < 32; timeFields++) {
      for (const hourCycle of HOUR_CYCLES) {
        const timeIndex = keyIndex.get(`${hourCycle}-${timeFields}`) ?? -1;
        const options = {...dateKey.options, ...keys[timeIndex]?.options};
        const full = skeletonOf(locale, options, data.nm, dateKey.prefer);
        const specialIndex = keyIndex.get(`E${dateKey.key[1]}-${hourCycle}-${timeFields}`);
        const glued = gluedPattern(dateKey, timeIndex, specialIndex, keyIndex, data);
        if (textLetters(full) !== textLetters(glued)) {
          bad++;
          if (samples.length < MAX_SAMPLES) samples.push(`${JSON.stringify(options)}: ${full} vs ${glued}`);
        }
      }
    }

  return {bad, samples};
}
