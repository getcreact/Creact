import {CURRENCIES, type CrNumberData, NUMBERS, UNITS} from "../data/numbers.js";
import {dataChain} from "../locale/data-locales.js";
import type {CurrencyNames, NumberLocale, NumberSymbols, UnitSpecs} from "./types.js";
import type {CrPluralCategory} from "../plural/types.js";

const EN_US = NUMBERS["en-US"];
const localeCache = new Map<string, NumberLocale>();

export function numberLocale(dataKey: string): NumberLocale {
  let locale = localeCache.get(dataKey);
  if (!locale) {
    locale = buildLocale(dataKey);
    localeCache.set(dataKey, locale);
  }

  return locale;
}

function toSymbols(symbols: readonly string[]): NumberSymbols {
  const at = (index: number): string => symbols[index] ?? "";

  return {
    decimal: at(0),
    group: at(1),
    minus: at(2),
    plus: at(3),
    exponent: at(5),
    exponentMinus: at(6),
    infinity: at(7),
    nan: at(8),
    approximately: at(9),
    currencyDecimal: at(10),
    currencyGroup: at(11),
  };
}

type CrNumberChain = readonly CrNumberData[];

function numberChain(dataKey: string): CrNumberChain {
  const chain = dataChain(dataKey)
    .map((key) => NUMBERS[key])
    .filter((d): d is CrNumberData => d !== undefined);

  return chain.length > 0 ? chain : [EN_US];
}

function firstInChain<T>(chain: CrNumberChain, read: (d: CrNumberData) => T | undefined): T | undefined {
  for (const data of chain) {
    const value = read(data);
    if (value) return value;
  }

  return undefined;
}

function englishField<K extends keyof CrNumberData>(key: K): NonNullable<CrNumberData[K]> {
  const value = EN_US[key];
  if (value === undefined || value === null) throw new Error(`Missing en-US number data: ${key}`);

  return value;
}

function chainField<K extends keyof CrNumberData>(chain: CrNumberChain, key: K): NonNullable<CrNumberData[K]> {
  return firstInChain(chain, (data) => data[key]) ?? englishField(key);
}

function listEntry(chain: CrNumberChain, key: "unit" | "cur", index: number): string {
  const value = firstInChain(chain, (data) => data[key]?.[index]) ?? "";

  return value === "~" ? "" : value;
}

function compactTable(chain: CrNumberChain, key: "s" | "l" | "c"): string[] {
  return firstInChain(chain, (data) => data.cmp?.[key]) ?? [];
}

function currencyNames(chain: CrNumberChain, code: string): CurrencyNames {
  const index = CURRENCIES.indexOf(code);
  const [symbol = "", narrow = "", name = ""] = index < 0 ? [] : listEntry(chain, "cur", index).split("~");
  const shownSymbol = symbol || code;

  return [shownSymbol, narrow || shownSymbol, name || code];
}

function unitNames(chain: CrNumberChain, name: string): UnitSpecs | null {
  const index = UNITS.indexOf(name);
  if (index < 0) return null;

  const [long = "", short = ""] = listEntry(chain, "unit", index).split("~");

  return [long, short || long];
}

function compoundNames(chain: CrNumberChain, name: string): UnitSpecs | null {
  const [long, short = long] = firstInChain(chain, (data) => data.cmpd?.[name]) ?? [];

  return long === undefined || short === undefined ? null : [long, short];
}

function buildLocale(dataKey: string): NumberLocale {
  const chain = numberChain(dataKey);
  const compactShort = expandCompact(compactTable(chain, "s"), []);

  return {
    symbols: toSymbols(chainField(chain, "sym")),
    groupings: chainField(chain, "grp"),
    patterns: chainField(chain, "pat"),
    rangeSeparator: chainField(chain, "rng"),
    compactShort,
    compactLong: expandCompact(compactTable(chain, "l"), compactShort),
    compactCurrency: expandCompact(compactTable(chain, "c"), []),
    currencyUnit: chainField(chain, "cun"),
    perPatterns: chainField(chain, "per"),
    currency: (code) => currencyNames(chain, code),
    unit: (name) => unitNames(chain, name),
    perUnit: (name, width) => firstInChain(chain, (data) => data.perUnit?.[name])?.[width] ?? "",
    compound: (name) => compoundNames(chain, name),
  };
}

function expandCompact(list: readonly string[], short: readonly string[]): string[] {
  const out: string[] = [];
  for (let index = 0; index < list.length; index++) {
    const entry = list[index] ?? "";
    if (entry === "=") out.push(short[index] ?? "");
    else if (entry === "^") out.push((out[index - 1] ?? "").replace(/0+/g, "$&0"));
    else out.push(entry);
  }

  return out;
}

const LETTERS: Readonly<Record<CrPluralCategory, string>> = {
  zero: "z",
  one: "o",
  two: "t",
  few: "f",
  many: "m",
  other: "",
};

function taggedForm(forms: readonly string[], letter: string): string | undefined {
  const tagged = forms.slice(1).find((form) => form[0] === letter);

  return tagged?.slice(1);
}

export function pickForm(spec: string, category: CrPluralCategory, exactlyOne = false): string {
  const forms = spec.split("|");
  const explicit = exactlyOne ? taggedForm(forms, "1") : undefined;
  if (explicit !== undefined) return explicit;
  const letter = LETTERS[category];

  return (letter ? taggedForm(forms, letter) : undefined) ?? forms[0] ?? "";
}
