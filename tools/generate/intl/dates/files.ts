import {intlSource, LOCALES} from "../codegen.ts";
import type {IntlFile} from "../types.ts";
import {encodeLocale} from "./encode-locale.ts";
import {encodeLocales} from "./encode-locales.ts";
import {patternKeys} from "./keys.ts";
import {collectLocaleData} from "./locale-data.ts";
import {joinList} from "./packing.ts";
import {fieldSizes, renderDatesModule} from "./render.ts";
import {compressLocaleFields} from "./tokens.ts";
import type {EncodedLocale, LocaleDateData} from "./types.ts";

const OUT = intlSource("data/dates.ts");

function encodeAll(collected: Readonly<Record<string, LocaleDateData>>, dictionary: string[], shapes: string[]): Record<string, EncodedLocale> {
  const encoded: Record<string, EncodedLocale> = {};
  for (const locale of LOCALES) {
    const data = collected[locale];
    if (!data) throw new Error(`dates: no data collected for ${locale}`);
    encoded[locale] = encodeLocale(data, dictionary, shapes);
  }

  return encoded;
}

export default function datesFiles(cachePath: string | undefined): IntlFile[] {
  const dictionary: string[] = [];
  const shapes: string[] = [];
  const report: string[] = [];
  const collected = collectLocaleData(patternKeys(), cachePath, report);
  const locales = encodeLocales(encodeAll(collected, dictionary, shapes));
  const patterns = joinList(dictionary);
  const text = renderDatesModule(locales, compressLocaleFields(locales, patterns, shapes));

  console.error(`dates.ts: ${Buffer.byteLength(text)} bytes; ${dictionary.length} patterns (${patterns.length} chars), ${shapes.length} shapes`);
  console.error("field sizes:", JSON.stringify(fieldSizes(locales)));
  for (const line of report) console.error(line);

  return [{path: OUT, content: text, format: true}];
}
