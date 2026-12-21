import {languageOf} from "../../../compiler/runtime-js/src/globals/intl/locale/data-locales.ts";
import {intern, intlSource, LOCALES} from "./codegen.ts";
import type {IntlFile} from "./types.ts";

type ListType = "conjunction" | "disjunction" | "unit";
type ListStyle = "long" | "short" | "narrow";
type PatternSet = readonly [pair: string, start: string, middle: string, end: string];

const OUT = intlSource("data/lists.ts");

const TYPES: readonly ListType[] = ["conjunction", "disjunction", "unit"];
const STYLES: readonly ListStyle[] = ["long", "short", "narrow"];
const MARKS = ["\u0001", "\u0002", "\u0003", "\u0004"];
const DIGITS = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
const SAMPLE_WORDS = ["Anna", "Bert", "Carl", "Dirk", "Emma", "Fred"];

function separators(text: string, count: number): string[] {
  const found: string[] = [];
  if (!text.startsWith(MARKS[0] ?? "") || !text.endsWith(MARKS[count - 1] ?? "")) throw new Error(`not infix: ${JSON.stringify(text)}`);
  for (let i = 0; i < count - 1; i++) {
    const from = text.indexOf(MARKS[i] ?? "") + 1;
    const to = text.indexOf(MARKS[i + 1] ?? "");
    if (from <= 0 || to < from) throw new Error(`markers out of order: ${JSON.stringify(text)}`);
    found.push(text.slice(from, to));
  }

  return found;
}

function joinWithPatterns([pair, start, middle, end]: PatternSet, items: readonly string[]): string {
  if (items.length < 2) return items.join("");
  if (items.length === 2) return `${items[0]}${pair}${items[1]}`;
  let joined = `${items[0]}${start}${items[1]}`;
  for (let i = 2; i < items.length - 1; i++) joined += middle + items[i];

  return `${joined}${end}${items[items.length - 1]}`;
}

function verifyPatternSet(formatter: Intl.ListFormat, set: PatternSet, where: string): void {
  for (let n = 0; n <= SAMPLE_WORDS.length; n++) {
    const items = SAMPLE_WORDS.slice(0, n);
    const expected = formatter.format(items);
    const joined = joinWithPatterns(set, items);
    if (expected !== joined) throw new Error(`${where} ${n}: ${expected} != ${joined}`);
  }
}

function patternSet(locale: string, type: ListType, style: ListStyle): PatternSet {
  const formatter = new Intl.ListFormat(locale, {type, style});
  const [pair = ""] = separators(formatter.format(MARKS.slice(0, 2)), 2);
  const [start = "", middle = "", end = ""] = separators(formatter.format(MARKS), 4);
  const set: PatternSet = [pair, start, middle, end];
  verifyPatternSet(formatter, set, `${locale} ${type} ${style}`);

  return set;
}

function localeRow(locale: string, separatorList: string[], setList: string[]): number[] {
  const row: number[] = [];
  for (const type of TYPES) {
    for (const style of STYLES) {
      const ids = patternSet(locale, type, style).map((separator) => intern(separatorList, separator));
      row.push(intern(setList, ids.join(", ")));
    }
  }

  return row;
}

function collectRows(separatorList: string[], setList: string[]): Map<string, number[]> {
  const rows = new Map(LOCALES.map((locale) => [locale, localeRow(locale, separatorList, setList)]));
  if (setList.length > DIGITS.length) throw new Error(`too many pattern sets: ${setList.length}`);

  return rows;
}

function languageDefaults(): Map<string, string> {
  const defaults = new Map<string, string>();
  for (const locale of LOCALES) {
    if (!defaults.has(languageOf(locale))) defaults.set(languageOf(locale), locale);
  }

  return defaults;
}

function digit(index: number): string {
  return DIGITS[index] ?? "";
}

function rowOf(rows: ReadonlyMap<string, readonly number[]>, locale: string | undefined): readonly number[] {
  const row = locale === undefined ? undefined : rows.get(locale);
  if (!row) throw new Error(`lists: no row for ${locale}`);

  return row;
}

function localeEntries(rows: ReadonlyMap<string, readonly number[]>): [string, string][] {
  const defaults = languageDefaults();
  const entries: [string, string][] = [];
  for (const locale of LOCALES) {
    const row = rowOf(rows, locale);
    const base = defaults.get(languageOf(locale));
    if (base === locale) {
      entries.push([locale, row.map(digit).join("")]);
      continue;
    }
    const baseRow = rowOf(rows, base);
    if (row.every((value, i) => value === baseRow[i])) continue;
    entries.push([locale, row.map((value, i) => (value === baseRow[i] ? "." : digit(value))).join("")]);
  }

  return entries;
}

function quoted(text: string): string {
  return JSON.stringify(text).replace(/ /g, "\\u00a0").replace(/ /g, "\\u202f");
}

function arrayDeclaration(head: string, items: readonly string[]): string {
  return `${head} = [${items.join(", ")}];`;
}

function renderListsModule(separatorList: readonly string[], setList: readonly string[], entries: readonly [string, string][]): string {
  return [
    arrayDeclaration("export const LIST_SEPARATORS: readonly string[]", separatorList.map(quoted)),
    "",
    arrayDeclaration(
      "export const LIST_SETS: readonly (readonly number[])[]",
      setList.map((set) => `[${set}]`),
    ),
    "",
    "export const LISTS: Readonly<Record<string, string>> = {",
    ...entries.map(([locale, row]) => `  ${quoted(locale)}: ${quoted(row)},`),
    "};",
    "",
  ].join("\n");
}

export default function listsFiles(): IntlFile[] {
  const separatorList: string[] = [];
  const setList: string[] = [];
  const entries = localeEntries(collectRows(separatorList, setList));
  const text = renderListsModule(separatorList, setList, entries);
  console.error(`lists.ts: ${Buffer.byteLength(text)} bytes, ${separatorList.length} separators, ${setList.length} sets`);

  return [{path: OUT, content: text, format: true}];
}
