import {SHAPE_ALPHABET, TOKEN_BASE} from "./constants.ts";
import type {CompressedFields, LocaleFields} from "./types.ts";

const LOCALE_FIELDS: readonly string[] = ["_", "p", "x", "mo", "ms", "wd", "ws", "er", "ap", "dp", "gl", "sg", "ds", "ts", "hc", "gm", "tz", "rg", "pc", "rt"];

export function renderDatesModule(locales: Readonly<Record<string, LocaleFields>>, compressed: CompressedFields): string {
  return [
    "export interface CrDateLocaleData {",
    ...LOCALE_FIELDS.map((field) => `  ${field}?: string;`),
    "}",
    "",
    `export const DATE_SHAPE_ALPHABET = ${JSON.stringify(SHAPE_ALPHABET)};`,
    "",
    `export const DATE_TOKEN_BASE = ${TOKEN_BASE};`,
    "",
    `export const DATE_TOKENS: readonly string[] = ${JSON.stringify(compressed.tokens)};`,
    "",
    `export const DATE_PATTERNS = ${JSON.stringify(compressed.patterns)};`,
    "",
    `export const DATE_SHAPES = ${JSON.stringify(compressed.shapes)};`,
    "",
    "export const DATE_LOCALES: Readonly<Record<string, CrDateLocaleData>> = {",
    ...Object.entries(locales).map(([locale, fields]) => `  ${JSON.stringify(locale)}: ${JSON.stringify(fields)},`),
    "};",
    "",
  ].join("\n");
}

export function fieldSizes(locales: Readonly<Record<string, LocaleFields>>): Record<string, number> {
  const sizes: Record<string, number> = {};
  for (const fields of Object.values(locales)) for (const [field, value] of Object.entries(fields)) sizes[field] = (sizes[field] ?? 0) + value.length;

  return sizes;
}
