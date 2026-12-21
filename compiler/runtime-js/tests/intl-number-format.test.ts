import {describe, expect, test} from "bun:test";

import type {CrNumberFormatOptions} from "../src/globals/intl/number/types.js";
import {CrNumberFormat} from "../src/globals/intl/number/number-format.js";

type CrFormatCase = [string, CrNumberFormatOptions, number | string, string];

const STYLE_CASES: CrFormatCase[] = [
  ["en-US", {style: "currency", currency: "USD", notation: "scientific"}, 1234, "$1.234E3"],
  ["en-US", {style: "currency", currency: "USD", notation: "engineering"}, 1234, "$1.234E3"],
  ["en-US", {style: "currency", currency: "USD", notation: "scientific"}, 1000, "$1E3"],
  ["en-US", {style: "currency", currency: "USD", notation: "compact"}, 1000, "$1K"],
  ["en-US", {style: "currency", currency: "KWD"}, 1234.5, "KWD\u00a01,234.500"],
  ["en-US", {style: "currency", currency: "BHD"}, 1, "BHD\u00a01.000"],
  ["en-US", {style: "currency", currency: "CLP"}, 1234.5, "CLP\u00a01,235"],
  ["en-US", {style: "currency", currency: "ISK"}, 1234.5, "ISK\u00a01,235"],
  ["en-US", {style: "unit", unit: "gram"}, 5, "5 g"],
  ["en-US", {style: "unit", unit: "inch", unitDisplay: "long"}, 5, "5 inches"],
  ["en-US", {style: "unit", unit: "inch", unitDisplay: "long"}, 1, "1 inch"],
  ["de-DE", {style: "unit", unit: "milliliter", unitDisplay: "long"}, 2, "2\u00a0Milliliter"],
  ["fr-FR", {style: "unit", unit: "terabyte"}, 3, "3\u202fTo"],
  ["ja-JP", {notation: "compact", compactDisplay: "long"}, 1e17, "10京"],
  ["ja-JP", {notation: "compact", compactDisplay: "long"}, 1e20, "10,000京"],
  ["zh-CN", {notation: "compact", compactDisplay: "long"}, 1e15, "1000万亿"],
  ["ko-KR", {notation: "compact", compactDisplay: "long"}, 1e16, "10,000조"],
  ["zh-TW", {notation: "compact", compactDisplay: "long"}, 1e17, "100,000兆"],
  ["en-IN", {}, 123456789.5, "12,34,56,789.5"],
  ["en-IN", {style: "currency", currency: "INR"}, 1234567, "₹12,34,567.00"],
  ["es-ES", {}, 1234, "1234"],
  ["es-ES", {}, 12345, "12.345"],
  ["es-ES", {useGrouping: "always"}, 1234, "1.234"],
  ["pl-PL", {}, 1234, "1234"],
  ["pt-PT", {}, 1234, "1234"],
  ["de-CH", {}, 1234567.5, "1’234’567.5"],
  ["de-CH", {style: "currency", currency: "CHF"}, -1234.5, "CHF-1’234.50"],
  ["fr-CH", {style: "currency", currency: "CHF"}, 1234.5, "1\u202f234.50\u00a0CHF"],
  ["ja-JP", {style: "currency", currency: "JPY"}, 1234567, "￥1,234,567"],
  ["ja-JP", {notation: "compact"}, 123456789, "1.2億"],
  ["zh-CN", {notation: "compact"}, 123456789, "1.2亿"],
  ["zh-TW", {style: "currency", currency: "TWD"}, 1234.5, "$1,234.50"],
  ["ko-KR", {notation: "compact", compactDisplay: "long"}, 15000, "1.5만"],
  ["ru-RU", {style: "unit", unit: "day", unitDisplay: "long"}, 1, "1 день"],
  ["ru-RU", {style: "unit", unit: "day", unitDisplay: "long"}, 3, "3 дня"],
  ["ru-RU", {style: "unit", unit: "day", unitDisplay: "long"}, 5, "5 дней"],
  ["ru-RU", {style: "unit", unit: "day", unitDisplay: "long"}, 21, "21 день"],
  ["ru-RU", {style: "unit", unit: "day", unitDisplay: "long"}, 1.5, "1,5 дня"],
  ["ru-RU", {style: "currency", currency: "RUB"}, 1234.5, "1\u00a0234,50\u00a0₽"],
  ["ru-RU", {notation: "compact", compactDisplay: "long"}, 5000000, "5 миллионов"],
  ["fr-FR", {notation: "compact", compactDisplay: "long"}, 2000000, "2 millions"],
  ["tr-TR", {style: "percent"}, 0.5, "%50"],
  ["sv-SE", {}, -1234.5, "\u22121\u00a0234,5"],
];

const INPUT_CASES: CrFormatCase[] = [
  ["en-US", {}, "1e999999", "∞"],
  ["en-US", {}, "-1e999999", "-∞"],
  ["en-US", {}, "1e-400", "0"],
  ["en-US", {}, "-1e-400", "-0"],
  ["en-US", {}, "1e400", "∞"],
  ["en-US", {}, "12345678901234567890.125", "12,345,678,901,234,567,890.125"],
  ["en-US", {}, "123456789012345678901234567890n", "123,456,789,012,345,678,901,234,567,890"],
];

const ROUNDING_CASES: CrFormatCase[] = [
  ["en-US", {maximumFractionDigits: 2}, 1.005, "1.01"],
  ["en-US", {maximumFractionDigits: 2, roundingMode: "halfEven"}, 2.345, "2.34"],
  ["en-US", {maximumFractionDigits: 2, roundingMode: "halfEven"}, 2.355, "2.36"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "ceil"}, -2.5, "-2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "ceil"}, 2.5, "3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "ceil"}, 2.4, "3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "floor"}, -2.5, "-3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "floor"}, 2.5, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "floor"}, 2.4, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "expand"}, -2.5, "-3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "expand"}, 2.5, "3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "expand"}, 2.4, "3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "trunc"}, -2.5, "-2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "trunc"}, 2.5, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "trunc"}, 2.4, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfCeil"}, -2.5, "-2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfCeil"}, 2.5, "3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfCeil"}, 2.4, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfFloor"}, -2.5, "-3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfFloor"}, 2.5, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfFloor"}, 2.4, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfExpand"}, -2.5, "-3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfExpand"}, 2.5, "3"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfExpand"}, 2.4, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfTrunc"}, -2.5, "-2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfTrunc"}, 2.5, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfTrunc"}, 2.4, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfEven"}, -2.5, "-2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfEven"}, 2.5, "2"],
  ["en-US", {maximumFractionDigits: 0, roundingMode: "halfEven"}, 2.4, "2"],
  ["en-US", {maximumSignificantDigits: 3}, 123456, "123,000"],
  ["en-US", {minimumSignificantDigits: 5}, 1.5, "1.5000"],
  ["en-US", {roundingIncrement: 5, minimumFractionDigits: 2, maximumFractionDigits: 2}, 1.234, "1.25"],
  ["en-US", {roundingIncrement: 25, minimumFractionDigits: 2, maximumFractionDigits: 2}, 1.3, "1.25"],
  ["en-US", {roundingPriority: "lessPrecision", maximumSignificantDigits: 3, maximumFractionDigits: 1}, 1.2345, "1.2"],
  ["en-US", {roundingPriority: "morePrecision", maximumSignificantDigits: 3, maximumFractionDigits: 1}, 1.2345, "1.23"],
  ["en-US", {trailingZeroDisplay: "stripIfInteger", minimumFractionDigits: 2}, 5, "5"],
  ["en-US", {trailingZeroDisplay: "stripIfInteger", minimumFractionDigits: 2}, 5.1, "5.10"],
  ["en-US", {useGrouping: false}, 1234567, "1234567"],
  ["en-US", {notation: "compact", useGrouping: "always"}, 1234, "1.2K"],
  ["en-US", {signDisplay: "negative"}, -0.0001, "0"],
  ["en-US", {signDisplay: "exceptZero"}, 0, "0"],
  ["en-US", {signDisplay: "never"}, -5, "5"],
];

function numericInput(text: number | string): number | string | bigint {
  return typeof text === "string" && text.endsWith("n") ? BigInt(text.slice(0, -1)) : text;
}

function formatted(locale: string, options: CrNumberFormatOptions, input: number | string): string {
  return new CrNumberFormat(locale, options).format(numericInput(input));
}

describe("CrNumberFormat.format matches Node", () => {
  test.each(STYLE_CASES)("%s %j formats %p", (locale, options, input, expected) => {
    expect(formatted(locale, options, input)).toBe(expected);
  });
});

describe("CrNumberFormat.format of string and bigint inputs", () => {
  test.each(INPUT_CASES)("%s %j formats %p", (locale, options, input, expected) => {
    expect(formatted(locale, options, input)).toBe(expected);
  });
});

describe("CrNumberFormat.format rounding, grouping and sign options", () => {
  test.each(ROUNDING_CASES)("%s %j formats %p", (locale, options, input, expected) => {
    expect(formatted(locale, options, input)).toBe(expected);
  });
});
