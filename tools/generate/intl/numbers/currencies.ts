import fail from "./fail.ts";
import {lastPart, numberFormat, requiredPart} from "./parts.ts";
import {literal} from "./pattern.ts";
import {pluralSamples, pluralSpec} from "./plurals.ts";
import type {PluralForms} from "./types.ts";
import {ARG_TOKENS, CURRENCIES, NAMED_CURRENCIES} from "./vocabulary.ts";

function currencyNameParts(locale: string, code: string, value: number): Intl.NumberFormatPart[] {
  return numberFormat(locale, {
    style: "currency",
    currency: code,
    currencyDisplay: "name",
    minimumFractionDigits: 0,
    maximumFractionDigits: 1,
  }).formatToParts(value);
}

function currencyName(locale: string, code: string): string {
  if (!NAMED_CURRENCIES.includes(code)) return code;
  const where = `${locale} ${code} name`;
  const names: PluralForms = new Map();
  for (const [category, value] of pluralSamples(locale)) {
    names.set(category, literal(lastPart(currencyNameParts(locale, code, value), where).value, where, ARG_TOKENS));
  }

  return pluralSpec(names, `${locale} ${code}`);
}

function currencySymbol(locale: string, options: Intl.NumberFormatOptions): string {
  return requiredPart(numberFormat(locale, options).formatToParts(1), "currency", `${locale} ${options.currency}`);
}

export function currencies(locale: string): Record<string, string[]> {
  const entries: Record<string, string[]> = {};
  for (const code of CURRENCIES) {
    const symbol = currencySymbol(locale, {style: "currency", currency: code});
    const narrow = currencySymbol(locale, {style: "currency", currency: code, currencyDisplay: "narrowSymbol"});
    entries[code] = [symbol, narrow === symbol ? "" : narrow, currencyName(locale, code)];
  }

  return entries;
}

function currencyUnitForm(locale: string, value: number): string {
  const where = `${locale} currency unit`;
  const parts = currencyNameParts(locale, "EUR", value);
  const name = lastPart(parts, where);
  const before = parts.at(-2);
  const separator = before?.type === "literal" ? before.value : "";
  if (name.type !== "currency") fail(`unexpected currency name layout in ${locale}`);

  return `{0}${literal(separator, where)}{1}`;
}

export function currencyUnitPattern(locale: string): string {
  const byCategory: PluralForms = new Map();
  for (const [category, value] of pluralSamples(locale)) byCategory.set(category, currencyUnitForm(locale, value));

  return pluralSpec(byCategory, `${locale} currency unit`);
}

export function currencyDigits(): Record<string, number> {
  const digits: Record<string, number> = {};
  for (const code of Intl.supportedValuesOf("currency")) {
    const fractionDigits = numberFormat("en", {style: "currency", currency: code}).resolvedOptions().maximumFractionDigits;
    if (fractionDigits !== undefined && fractionDigits !== 2) digits[code] = fractionDigits;
  }

  return digits;
}
