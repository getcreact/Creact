import type {Width} from "./types.ts";

export const CURRENCIES: readonly string[] = "USD EUR GBP JPY CNY CHF CAD AUD NZD SEK NOK DKK PLN CZK HUF TRY RUB UAH INR BRL MXN KRW HKD TWD SGD ZAR ILS AED SAR THB IDR".split(" ");

export const UNITS: readonly string[] = (
  "percent millisecond second minute hour day week month year byte kilobyte megabyte gigabyte " +
  "meter kilometer mile kilogram liter celsius fahrenheit " +
  "acre bit centimeter degree fluid-ounce foot gallon gigabit gram hectare inch kilobit megabit " +
  "microsecond mile-scandinavian milliliter millimeter nanosecond ounce petabyte pound stone " +
  "terabit terabyte yard"
).split(" ");

export const NAMED_CURRENCIES: readonly string[] = "USD EUR GBP JPY CNY CHF CAD AUD INR SEK".split(" ");

export const WIDTHS: readonly Width[] = ["long", "short"];

export const CATEGORY_LETTER: Readonly<Record<string, string>> = {zero: "z", one: "o", two: "t", few: "f", many: "m"};

export const CORE = String.fromCharCode(0);

export const ARG_TOKENS = /\{[01]\}|\|/;

export const ROMANCE: readonly string[] = ["fr", "es", "it", "pt", "ca"];
