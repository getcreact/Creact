import {languageOf} from "../../../../compiler/runtime-js/src/globals/intl/locale/data-locales.ts";
import {intlSource, LOCALES} from "../codegen.ts";
import type {IntlFile} from "../types.ts";
import {compress, dedupeWidths} from "./compress.ts";
import {currencyDigits} from "./currencies.ts";
import diffFromBase from "./diff.ts";
import localeNumberData from "./locale-data.ts";
import type {CompressedNumberData, NumberDataDiff} from "./types.ts";
import {unitSpecs} from "./units.ts";
import {CURRENCIES, UNITS} from "./vocabulary.ts";

const OUT = intlSource("data/numbers.ts");

const TYPES_DECLARATION = `export interface CrNumberData {
  sym?: string[];
  grp?: number[];
  pat?: string[];
  rng?: string;
  cmp?: {s?: string[]; l?: string[]; c?: string[]};
  cur?: string[];
  cun?: string;
  unit?: string[];
  per?: string[];
  perUnit?: Record<string, string[]>;
  cmpd?: Record<string, string[]>;
}
`;

function coverBaseOverrides(full: CompressedNumberData, base: CompressedNumberData | undefined, locale: string): void {
  for (const unit of Object.keys(base?.cmpd ?? {})) full.cmpd[unit] ??= dedupeWidths(unitSpecs(locale, unit));
  for (const unit of Object.keys(base?.perUnit ?? {})) full.perUnit[unit] ??= [""];
}

function encodeAllLocales(): Record<string, NumberDataDiff> {
  const languageDefaults = new Map<string, CompressedNumberData>();
  const encoded: Record<string, NumberDataDiff> = {};
  for (const locale of LOCALES) {
    process.stderr.write(`${locale} `);
    const full = compress(localeNumberData(locale));
    const base = languageDefaults.get(languageOf(locale));
    coverBaseOverrides(full, base, locale);
    if (base) {
      encoded[locale] = diffFromBase(full, base);
    } else {
      languageDefaults.set(languageOf(locale), full);
      encoded[locale] = full;
    }
  }
  process.stderr.write("\n");

  return encoded;
}

function renderNumbersModule(encoded: Readonly<Record<string, NumberDataDiff>>): string {
  const entries = Object.entries(encoded)
    .map(([locale, data]) => `  ${JSON.stringify(locale)}: ${JSON.stringify(data)},`)
    .join("\n");

  return `${TYPES_DECLARATION}
export const CURRENCY_DIGITS: Readonly<Record<string, number>> = ${JSON.stringify(currencyDigits())};

export const CURRENCIES: readonly string[] = ${JSON.stringify(CURRENCIES)};

export const UNITS: readonly string[] = ${JSON.stringify(UNITS)};

export const NUMBERS: Readonly<Record<string, CrNumberData>> = {
${entries}
};
`;
}

export default function numbersFiles(): IntlFile[] {
  const body = renderNumbersModule(encodeAllLocales());
  process.stderr.write(`numbers.ts: ${Buffer.byteLength(body)} bytes\n`);

  return [{path: OUT, content: body, format: false}];
}
