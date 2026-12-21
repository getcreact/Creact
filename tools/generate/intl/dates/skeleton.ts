import {template} from "./template.ts";
import type {Names, Preference} from "./types.ts";

const WIDTH_OF: Readonly<Record<number, string>> = {3: "short", 4: "long", 5: "narrow"};
const ERA_WIDTH_OF: Readonly<Record<number, string>> = {1: "short", 4: "long", 5: "narrow"};
const WIDTH_FIELDS: Readonly<Record<string, string>> = {y: "year", M: "month", L: "month", d: "day", h: "hour", H: "hour"};

export function mapFields(pattern: string, mapRun: (run: string) => string): string {
  let out = "";
  let i = 0;
  while (i < pattern.length) {
    const letter = pattern[i] ?? "";
    if (letter === "'") {
      const close = pattern.indexOf("'", i + 1);
      out += pattern.slice(i, close + 1);
      i = close + 1;
    } else if (/[A-Za-z]/.test(letter)) {
      let end = i;
      while (pattern[end] === letter) end++;
      out += mapRun(pattern.slice(i, end));
      i = end;
    } else {
      out += letter;
      i++;
    }
  }

  return out;
}

function isMonthLetter(letter: string): boolean {
  return letter === "M" || letter === "L";
}

function wantedWidth(letter: string, prefer: Preference): string | undefined {
  if (letter === "G") return prefer.era;

  return letter === "E" || letter === "c" ? prefer.weekday : prefer.month;
}

function skeletonTemplate(pattern: string, prefer: Preference): string {
  return mapFields(pattern, (run) => {
    const letter = run[0] ?? "";
    if (!"MLEcG".includes(letter) || (isMonthLetter(letter) && run.length < 3)) return run;
    const width = letter === "G" ? ERA_WIDTH_OF[run.length] : WIDTH_OF[run.length];
    const wanted = wantedWidth(letter, prefer);
    if (width !== wanted) throw new Error(`width ${run} for ${wanted} in ${pattern}`);

    return letter === "G" ? "G" : letter.repeat(3);
  });
}

export function skeletonOf(locale: string, options: Intl.DateTimeFormatOptions, names: Names, prefer: Preference): string {
  return skeletonTemplate(template(locale, options, names, prefer), prefer);
}

export function adjustWidths(pattern: string, widths: Readonly<Record<string, number>>): string {
  return mapFields(pattern, (run) => {
    const letter = run[0] ?? "";
    const field = WIDTH_FIELDS[letter];
    const width = field === undefined ? undefined : widths[field];
    if (field === undefined || width === undefined || (isMonthLetter(letter) && run.length > 2)) return run;
    if (field === "hour" && width !== 2) return run;

    return letter.repeat(width);
  });
}
