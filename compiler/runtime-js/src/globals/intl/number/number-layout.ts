import {isPercentUnit, outerAffixesFor, PatternIndex} from "./number-affixes.js";
import {numberLocale} from "./number-locale.js";
import type {GroupSizes, NumberFormatSpec, NumberLayout, NumberLocale} from "./types.js";

function patternIndex(spec: NumberFormatSpec): PatternIndex {
  switch (spec.style) {
    case "currency":
      if (spec.currencyDisplay === "name") return PatternIndex.CurrencyName;

      return spec.currencySign === "accounting" ? PatternIndex.Accounting : PatternIndex.Currency;
    case "percent":
      return spec.notation === "compact" ? PatternIndex.Decimal : PatternIndex.Percent;
    default:
      return PatternIndex.Decimal;
  }
}

function groupSizes(spec: NumberFormatSpec, groupings: readonly number[]): GroupSizes | null {
  if (spec.useGrouping === false) return null;
  const at = groupings.length > 3 ? patternIndex(spec) * 3 : 0;
  const [primary = 3, secondary = 0, localeMin = 1] = groupings.slice(at, at + 3);
  const min = spec.useGrouping === "always" ? 1 : spec.useGrouping === "min2" ? Math.max(2, localeMin) : localeMin;

  return {primary, secondary: secondary || primary, min};
}

function compactTable(spec: NumberFormatSpec, data: NumberLocale): readonly string[] {
  if (spec.notation !== "compact") return [];
  if (spec.style === "currency" && spec.currencyDisplay !== "name") return data.compactCurrency;

  return spec.compactDisplay === "long" ? data.compactLong : data.compactShort;
}

function currencyText(spec: NumberFormatSpec, data: NumberLocale): string {
  if (spec.style !== "currency") return "";
  const [symbol, narrow] = data.currency(spec.currency);
  switch (spec.currencyDisplay) {
    case "code":
      return spec.currency;
    case "narrowSymbol":
      return narrow;
    default:
      return symbol;
  }
}

export function numberLayout(spec: NumberFormatSpec): NumberLayout {
  const data = numberLocale(spec.dataKey);
  const isCurrency = spec.style === "currency";
  const percentUnit = isPercentUnit(spec);
  const pattern = percentUnit ? PatternIndex.Percent : patternIndex(spec);

  return {
    dataKey: spec.dataKey,
    data,
    notation: spec.notation,
    signDisplay: spec.signDisplay,
    digits: spec.digits,
    percentScaled: spec.style === "percent",
    grouping: groupSizes(spec, data.groupings),
    decimal: isCurrency ? data.symbols.currencyDecimal : data.symbols.decimal,
    group: isCurrency ? data.symbols.currencyGroup : data.symbols.group,
    compactTable: compactTable(spec, data),
    currencyCompact: isCurrency && spec.currencyDisplay !== "name",
    pattern: data.patterns[pattern] || (data.patterns[PatternIndex.Decimal] ?? ""),
    currency: currencyText(spec, data),
    percentType: percentUnit ? "unit" : "percentSign",
    outer: outerAffixesFor(spec, data),
  };
}
