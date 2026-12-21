import {supportedCurrencies, supportedUnits} from "../number/number-format.js";
import {supportedTimeZones} from "../time-zone/table.js";
import {canonicalizeLocaleList} from "./canonical.js";
import {COLLATIONS} from "./data-locales.js";

export function crGetCanonicalLocales(locales?: unknown): string[] {
  return canonicalizeLocaleList(locales);
}

export function crSupportedValuesOf(key: unknown): string[] {
  switch (String(key)) {
    case "calendar":
      return ["gregory"];
    case "collation":
      return [...new Set(Object.values(COLLATIONS).flat())].sort();
    case "currency":
      return supportedCurrencies();
    case "numberingSystem":
      return ["latn"];
    case "timeZone":
      return supportedTimeZones();
    case "unit":
      return supportedUnits();
    default:
      throw new RangeError(`Invalid key : ${String(key)}`);
  }
}
