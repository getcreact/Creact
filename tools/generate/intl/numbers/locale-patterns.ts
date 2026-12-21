import fail from "./fail.ts";
import {numberFormat} from "./parts.ts";
import {toPattern, unitsAsLiterals} from "./pattern.ts";
import {patternOptions} from "./symbols.ts";
import {ARG_TOKENS} from "./vocabulary.ts";

function signedPattern(locale: string, options: Intl.NumberFormatOptions, where: string): string {
  const positive = toPattern(numberFormat(locale, options).formatToParts(1), where);
  const negative = toPattern(numberFormat(locale, options).formatToParts(-1), where);

  return negative === `-${positive}` ? positive : `${positive};${negative}`;
}

function currencyNamePattern(locale: string, options: Intl.NumberFormatOptions): string {
  const parts = numberFormat(locale, options).formatToParts(1);
  const beforeName = parts.at(-2) ?? fail(`no currency name parts in ${locale}`);
  const nameLength = beforeName.type === "literal" ? 2 : 1;
  const pattern = toPattern(parts.slice(0, parts.length - nameLength), `${locale} name`);

  return pattern === "{0}" ? "" : pattern;
}

function compactPercentPattern(locale: string): string {
  const parts = unitsAsLiterals(numberFormat(locale, {style: "percent", notation: "compact"}).formatToParts(1));
  const pattern = toPattern(parts, `${locale} compact percent`, {forbidden: ARG_TOKENS});

  return pattern === "{0}%" ? "" : pattern;
}

export default function localePatterns(locale: string): string[] {
  const options = patternOptions(locale);

  return [
    signedPattern(locale, options.decimal, `${locale} decimal`),
    signedPattern(locale, options.percent, `${locale} percent`),
    signedPattern(locale, options.currency, `${locale} currency`),
    signedPattern(locale, options.accounting, `${locale} accounting`),
    currencyNamePattern(locale, options.name),
    compactPercentPattern(locale),
  ];
}
