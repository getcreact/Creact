import compactSpecs from "./compact.ts";
import {currencies, currencyUnitPattern} from "./currencies.ts";
import localePatterns from "./locale-patterns.ts";
import {groupings, probeCurrency, rangeInfix, symbols} from "./symbols.ts";
import type {NumberData} from "./types.ts";
import {localeUnits} from "./units.ts";

export default function localeNumberData(locale: string): NumberData {
  const units = localeUnits(locale);

  return {
    sym: symbols(locale),
    grp: groupings(locale),
    pat: localePatterns(locale),
    rng: rangeInfix(locale),
    cmp: {
      s: compactSpecs(locale, {notation: "compact"}),
      l: compactSpecs(locale, {notation: "compact", compactDisplay: "long"}),
      c: compactSpecs(locale, {notation: "compact", ...probeCurrency(locale)}),
    },
    cur: currencies(locale),
    cun: currencyUnitPattern(locale),
    unit: units.simple,
    per: units.perPattern,
    perUnit: units.perUnit,
    cmpd: units.compounds,
  };
}
