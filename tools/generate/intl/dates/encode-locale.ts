import {intern} from "../codegen.ts";
import {SHAPE_ALPHABET, WIDTHS} from "./constants.ts";
import type {EncodedLocale, LocaleDateData, Names, WidthLists} from "./types.ts";

function initial(text: string): string {
  return (Array.from(text)[0] ?? "").toUpperCase();
}

function alphabetPair(index: number): string {
  const size = SHAPE_ALPHABET.length;

  return `${SHAPE_ALPHABET[Math.floor(index / size)]}${SHAPE_ALPHABET[index % size]}`;
}

function shapeLetter(index: number, unique: readonly string[]): string {
  const letter = SHAPE_ALPHABET[index];
  if (letter === undefined) throw new Error(`too many patterns: ${unique.join("  ")}`);

  return letter;
}

function encodePatternShape(data: LocaleDateData, dictionary: string[], shapes: string[]): {p: string; x: string} {
  const unique: string[] = [];
  const shape = data.pats.map((pattern) => shapeLetter(intern(unique, pattern), unique)).join("");
  const patternReference = (pattern: string) => alphabetPair(intern(dictionary, pattern));
  const references = unique.map(patternReference);
  const exceptions = data.twoDigit.map(([keyIndex, bits, pattern]) => alphabetPair(keyIndex) + SHAPE_ALPHABET[bits] + patternReference(pattern)).join("");

  return {p: `${intern(shapes, shape).toString(36)},${references.join("")}`, x: exceptions};
}

function encodeDayPeriods(dayPeriods: WidthLists): string[] {
  const periodNames: string[] = [];
  const periodMap = WIDTHS.map((width) => dayPeriods[width].map((name) => intern(periodNames, name).toString(36)).join(""));

  return [...periodNames, ...periodMap];
}

function flatNames(lists: WidthLists): string[] {
  return WIDTHS.flatMap((width) => (width === "narrow" ? lists.narrow.map((name, i) => (name === initial(lists.short[i] ?? "") ? "" : name)) : lists[width]));
}

function nameLists(names: Names): Record<string, readonly string[]> {
  return {
    mo: flatNames(names.monthFormat),
    ms: flatNames(names.monthStand),
    wd: flatNames(names.dayFormat),
    ws: flatNames(names.dayStand),
    er: WIDTHS.flatMap((width) => names.era[width]),
    ap: names.ampm,
  };
}

function hourCycles(data: LocaleDateData): string {
  return data.hc === data.hc12 ? data.hc : `${data.hc},${data.hc12}`;
}

export function encodeLocale(data: LocaleDateData, dictionary: string[], shapes: string[]): EncodedLocale {
  return {
    scalars: {
      ...encodePatternShape(data, dictionary, shapes),
      hc: hourCycles(data),
      pc: data.rel.order.join(","),
    },
    lists: {
      ...nameLists(data.nm),
      dp: encodeDayPeriods(data.dayPeriods),
      gl: data.glue,
      sg: data.styleGlue,
      ds: data.dateStyles,
      ts: data.timeStyles,
      gm: data.gmt,
      tz: [data.utc, ...data.mz.flat()],
      rg: [data.range.fallback, ...data.range.times.h12, ...data.range.times.h23, data.range.rangeGlue],
      rt: Object.values(data.rel.rt).flatMap((entry) => [...entry.future, ...entry.past, ...entry.words]),
    },
  };
}
