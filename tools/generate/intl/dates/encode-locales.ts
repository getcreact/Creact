import {languageOf} from "../../../../compiler/runtime-js/src/globals/intl/locale/data-locales.ts";
import {LOCALES} from "../codegen.ts";
import {SEP} from "./constants.ts";
import {diffList, packField} from "./packing.ts";
import type {EncodedLocale, LocaleFields} from "./types.ts";

const LIST_DEFAULT: Readonly<Record<string, string>> = {ms: "mo", ws: "wd"};

function sameList(list: readonly string[], other: readonly string[] | undefined): boolean {
  return list.join(SEP) === other?.join(SEP);
}

function encodeBase(locale: EncodedLocale): LocaleFields {
  const fields: LocaleFields = {...locale.scalars};
  for (const [field, list] of Object.entries(locale.lists)) {
    const defaultField = LIST_DEFAULT[field];
    if (defaultField && sameList(list, locale.lists[defaultField])) continue;
    fields[field] = packField(field, list);
  }

  return fields;
}

function encodeVariant(locale: EncodedLocale, base: EncodedLocale, baseKey: string): LocaleFields {
  const fields: LocaleFields = {_: baseKey};
  for (const [field, value] of Object.entries(locale.scalars)) if (value !== base.scalars[field]) fields[field] = value;
  for (const [field, list] of Object.entries(locale.lists)) {
    const baseList = base.lists[field] ?? [];
    if (sameList(list, baseList)) continue;
    fields[field] = diffList(list, baseList, packField(field, list));
  }

  return fields;
}

function encodedLocale(encoded: Readonly<Record<string, EncodedLocale>>, locale: string): EncodedLocale {
  const data = encoded[locale];
  if (!data) throw new Error(`dates: no data for ${locale}`);

  return data;
}

function smallestVariant(encoded: Readonly<Record<string, EncodedLocale>>, locale: string, bases: readonly string[]): LocaleFields {
  let best: LocaleFields | null = null;
  for (const base of bases) {
    const diff = encodeVariant(encodedLocale(encoded, locale), encodedLocale(encoded, base), base);
    if (!best || JSON.stringify(diff).length < JSON.stringify(best).length) best = diff;
  }
  if (!best) throw new Error(`dates: no base for ${locale}`);

  return best;
}

export function encodeLocales(encoded: Readonly<Record<string, EncodedLocale>>): Record<string, LocaleFields> {
  const out: Record<string, LocaleFields> = {};
  for (const locale of LOCALES) {
    const bases = Object.keys(out).filter((other) => languageOf(other) === languageOf(locale));
    out[locale] = bases.length === 0 ? encodeBase(encodedLocale(encoded, locale)) : smallestVariant(encoded, locale, bases);
  }

  return out;
}
