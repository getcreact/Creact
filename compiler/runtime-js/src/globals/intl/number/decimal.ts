import toNumberPrimitive from "./number-primitive.js";
import type {CrDecimal, CrNumeric} from "./types.js";

const ZERO_CHAR_CODE = 48;
const DECIMAL_LITERAL = /^([+-]?)(\d*)(?:\.(\d*))?(?:[eE]([+-]?\d+))?$/;
const STRICT_DECIMAL = /^[+-]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?$/;
const NON_DECIMAL_INTEGER = /^0[xX][0-9a-fA-F]+$|^0[oO][0-7]+$|^0[bB][01]+$/;
const SIGNED_INFINITY = /^[+-]?Infinity$/;

export function makeDecimal(negative: boolean, digits: string, exponent: number): CrDecimal {
  let start = 0;
  while (start < digits.length && digits.charCodeAt(start) === ZERO_CHAR_CODE) start++;
  let end = digits.length;
  while (end > start && digits.charCodeAt(end - 1) === ZERO_CHAR_CODE) end--;
  const kept = digits.slice(start, end);

  return {negative, digits: kept, exponent: kept === "" ? 0 : exponent + (digits.length - end)};
}

function parseDecimalLiteral(text: string, negative?: boolean): CrDecimal | null {
  const match = DECIMAL_LITERAL.exec(text);
  if (!match) return null;
  const integer = match[2] ?? "";
  const fraction = match[3] ?? "";
  if (integer === "" && fraction === "") return null;

  return makeDecimal(negative ?? match[1] === "-", integer + fraction, Number(match[4] ?? 0) - fraction.length);
}

function decimalFromNumber(x: number): CrNumeric {
  if (!Number.isFinite(x)) return x;

  return parseDecimalLiteral(String(Math.abs(x)), x < 0 || Object.is(x, -0)) ?? x;
}

function decimalFromBigInt(x: bigint): CrDecimal {
  const negative = x < 0n;

  return makeDecimal(negative, (negative ? -x : x).toString(), 0);
}

export function decimalFromString(source: string): CrNumeric {
  const text = source.trim();
  if (text === "") return makeDecimal(false, "", 0);
  if (SIGNED_INFINITY.test(text)) return text[0] === "-" ? -Infinity : Infinity;
  if (NON_DECIMAL_INTEGER.test(text)) return decimalFromBigInt(BigInt(text));
  if (!STRICT_DECIMAL.test(text)) return Number.NaN;

  const rounded = Number(text);
  if (!Number.isFinite(rounded)) return rounded;
  if (rounded === 0) return makeDecimal(text[0] === "-", "", 0);

  return parseDecimalLiteral(text) ?? rounded;
}

export function toDecimal(value: unknown): CrNumeric {
  const primitive = toNumberPrimitive(value);
  if (typeof primitive === "bigint") return decimalFromBigInt(primitive);
  if (typeof primitive === "string") return decimalFromString(primitive);
  if (typeof primitive === "symbol") throw new TypeError("Cannot convert a Symbol value to a number");

  return decimalFromNumber(Number(primitive));
}

export function magnitudeOf(decimal: CrDecimal): number {
  return decimal.digits === "" ? 0 : decimal.exponent + decimal.digits.length - 1;
}

export function shiftDecimal(decimal: CrDecimal, places: number): CrDecimal {
  return decimal.digits === "" ? decimal : {negative: decimal.negative, digits: decimal.digits, exponent: decimal.exponent + places};
}

export function sameDecimal(a: CrDecimal, b: CrDecimal): boolean {
  return a.negative === b.negative && a.digits === b.digits && a.exponent === b.exponent;
}

export function decimalDigits(decimal: CrDecimal, minimumFraction: number): {integer: string; fraction: string} {
  let integer = "0";
  let fraction = "";
  if (decimal.exponent >= 0) {
    if (decimal.digits !== "") integer = decimal.digits + "0".repeat(decimal.exponent);
  } else {
    const point = decimal.digits.length + decimal.exponent;
    if (point > 0) {
      integer = decimal.digits.slice(0, point);
      fraction = decimal.digits.slice(point);
    } else {
      fraction = "0".repeat(-point) + decimal.digits;
    }
  }
  if (fraction.length < minimumFraction) fraction += "0".repeat(minimumFraction - fraction.length);

  return {integer, fraction};
}
