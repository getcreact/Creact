import {DATE_LOCALES, DATE_TOKEN_BASE, DATE_TOKENS} from "../data/dates.js";
import type {Width} from "./types.js";

type DateLocaleRecord = (typeof DATE_LOCALES)[string];
type DateField = Exclude<keyof DateLocaleRecord, "_">;
type NameField = "mo" | "ms" | "wd" | "ws";

export const WIDTH_INDEX: Readonly<Record<Width, number>> = {long: 0, short: 1, narrow: 2};

export const LIST_SEPARATOR = "|";

const FALLBACK_DATA_KEY = "en-US";
const TOKEN_CHARACTERS = /[԰-߿]/g;
const LIST_DEFAULT: Partial<Record<DateField, DateField>> = {ms: "mo", ws: "wd"};

const listCache = new Map<string, readonly string[]>();
const categoryCache = new Map<string, readonly string[]>();

export function expandTokens(text: string): string {
  return text.replace(TOKEN_CHARACTERS, (character) => DATE_TOKENS[character.charCodeAt(0) - DATE_TOKEN_BASE] ?? character);
}

export function dateScalar(dataKey: string, field: DateField): string {
  let record: DateLocaleRecord | undefined = DATE_LOCALES[dataKey];
  while (record) {
    const value = record[field];
    if (value !== undefined) return expandTokens(value);
    record = record._ ? DATE_LOCALES[record._] : undefined;
  }

  return "";
}

function unpackList(text: string): string[] {
  const list: string[] = [];
  for (const item of text.split(LIST_SEPARATOR)) {
    const repeated = item.length > 1 && item.startsWith("^");
    list.push(repeated ? (list[list.length - Number.parseInt(item.slice(1), 36)] ?? "") : item);
  }

  return list;
}

function expandRelativeTimeBlocks(list: readonly string[], blockSize: number): string[] {
  const expanded: string[] = [];
  for (const item of list) {
    if (item === "=") expanded.push(...expanded.slice(expanded.length - blockSize));
    else expanded.push(item);
  }

  return expanded;
}

function applyChanges(base: readonly string[], changes: string): string[] {
  const list = base.slice();
  for (const change of changes.split(LIST_SEPARATOR)) {
    const colon = change.indexOf(":");
    list[Number.parseInt(change.slice(0, colon), 36)] = change.slice(colon + 1);
  }

  return list;
}

function inheritedList(dataKey: string, record: DateLocaleRecord, field: DateField): readonly string[] {
  if (record._) return dateList(record._, field);
  const fallback = LIST_DEFAULT[field];

  return fallback ? dateList(dataKey, fallback) : [];
}

function decodeList(dataKey: string, field: DateField): readonly string[] {
  const record = DATE_LOCALES[dataKey] ?? DATE_LOCALES[FALLBACK_DATA_KEY];
  if (!record) return [];
  const raw = record[field];
  if (raw === undefined) return inheritedList(dataKey, record, field);

  const text = expandTokens(raw);
  if (text.startsWith("~")) return applyChanges(dateList(record._ ?? FALLBACK_DATA_KEY, field), text.slice(1));
  const list = unpackList(text);

  return field === "rt" ? expandRelativeTimeBlocks(list, relativeTimeBlockSize(pluralOrder(dataKey).length)) : list;
}

export function dateList(dataKey: string, field: DateField): readonly string[] {
  const cacheKey = `${dataKey}/${field}`;
  let list = listCache.get(cacheKey);
  if (!list) {
    list = decodeList(dataKey, field);
    listCache.set(cacheKey, list);
  }

  return list;
}

export function dateListEntry(dataKey: string, field: DateField, index: number): string {
  return dateList(dataKey, field)[index] ?? "";
}

export function pluralOrder(dataKey: string): readonly string[] {
  let order = categoryCache.get(dataKey);
  if (!order) {
    order = dateScalar(dataKey, "pc").split(",");
    categoryCache.set(dataKey, order);
  }

  return order;
}

export function relativeTimeBlockSize(categoryCount: number): number {
  return 2 * categoryCount + 5;
}

export function calendarName(dataKey: string, field: NameField, width: Width, count: number, index: number): string {
  const list = dateList(dataKey, field);
  const name = list[WIDTH_INDEX[width] * count + index] ?? "";
  if (width !== "narrow" || name !== "") return name;

  const [firstCharacter = ""] = list[count + index] ?? "";

  return firstCharacter.toUpperCase();
}
