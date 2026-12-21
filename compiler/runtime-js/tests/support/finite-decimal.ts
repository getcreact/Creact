import type {CrDecimal} from "../../src/globals/intl/number/types.js";
import {decimalDigits, decimalFromString} from "../../src/globals/intl/number/decimal.js";

export function finiteDecimal(text: string): CrDecimal {
  const decimal = decimalFromString(text);
  if (typeof decimal === "number") throw new Error(`not a finite decimal: ${text}`);

  return decimal;
}

export function plainDecimal(decimal: CrDecimal): string {
  const {integer, fraction} = decimalDigits(decimal, 0);

  return (decimal.negative ? "-" : "") + integer + (fraction === "" ? "" : `.${fraction}`);
}
