import fail from "./fail.ts";
import {hasPart, numberFormat, requiredPart} from "./parts.ts";
import sameJson from "./same-json.ts";
import {CURRENCIES} from "./vocabulary.ts";

export function probeCurrency(locale: string): Intl.NumberFormatOptions {
  for (const code of ["EUR", "USD", "GBP", "JPY", ...CURRENCIES]) {
    const options: Intl.NumberFormatOptions = {style: "currency", currency: code, currencyDisplay: "narrowSymbol"};
    const symbol = requiredPart(numberFormat(locale, options).formatToParts(1), "currency", `${locale} ${code}`);
    if (/^\p{Sc}+$/u.test(symbol)) return options;
  }

  return fail(`no currency with a sign symbol in ${locale}`);
}

export function symbols(locale: string): string[] {
  const scientific = numberFormat(locale, {notation: "scientific"}).formatToParts(0.001);
  const money = numberFormat(locale, {...probeCurrency(locale), useGrouping: "always"}).formatToParts(1234567.5);
  const symbol = (parts: readonly Intl.NumberFormatPart[], type: string) => requiredPart(parts, type, `${locale} symbols`);

  return [
    symbol(numberFormat(locale).formatToParts(1.5), "decimal"),
    symbol(numberFormat(locale, {useGrouping: "always"}).formatToParts(1234567), "group"),
    symbol(numberFormat(locale).formatToParts(-1), "minusSign"),
    symbol(numberFormat(locale, {signDisplay: "always"}).formatToParts(1), "plusSign"),
    symbol(numberFormat(locale, {style: "percent"}).formatToParts(1), "percentSign"),
    symbol(scientific, "exponentSeparator"),
    symbol(scientific, "exponentMinusSign"),
    symbol(numberFormat(locale).formatToParts(Infinity), "infinity"),
    symbol(numberFormat(locale).formatToParts(NaN), "nan"),
    symbol(numberFormat(locale).formatRangeToParts(1, 1), "approximatelySign"),
    symbol(money, "decimal"),
    symbol(money, "group"),
  ];
}

function groupsAt(locale: string, options: Intl.NumberFormatOptions, value: number): boolean {
  return hasPart(numberFormat(locale, options).formatToParts(value), "group");
}

function grouping(locale: string, options: Intl.NumberFormatOptions): number[] {
  const scale = options.style === "percent" ? 100 : 1;
  const integerLengths = numberFormat(locale, {...options, useGrouping: "always"})
    .formatToParts(1234567890 / scale)
    .filter((part) => part.type === "integer")
    .map((part) => part.value.length);
  const primary = integerLengths[integerLengths.length - 1];
  const secondary = integerLengths[integerLengths.length - 2];
  let minimum = 1;
  if (!groupsAt(locale, options, 10 ** primary / scale)) minimum = groupsAt(locale, options, 10 ** (primary + 1) / scale) ? 2 : 3;

  return [primary, secondary, minimum];
}

export function patternOptions(locale: string): Readonly<Record<"decimal" | "percent" | "currency" | "accounting" | "name", Intl.NumberFormatOptions>> {
  const currency = probeCurrency(locale);

  return {
    decimal: {},
    percent: {style: "percent"},
    currency,
    accounting: {...currency, currencySign: "accounting"},
    name: {...currency, currencyDisplay: "name"},
  };
}

export function groupings(locale: string): number[] {
  const all = Object.values(patternOptions(locale)).map((options) => grouping(locale, options));
  const first = all[0] ?? fail(`no groupings in ${locale}`);

  return all.every((each) => sameJson(each, first)) ? first : all.flat();
}

export function rangeInfix(locale: string): string {
  const shared = numberFormat(locale)
    .formatRangeToParts(1, 5)
    .find((part) => part.source === "shared");

  return shared?.value ?? fail(`no shared range part in ${locale}`);
}
