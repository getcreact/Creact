import {makeDecimal} from "./decimal.js";
import type {CrDecimal, CrRoundingMode} from "./types.js";

export const ROUNDING_MODES: readonly CrRoundingMode[] = ["ceil", "floor", "expand", "trunc", "halfCeil", "halfFloor", "halfExpand", "halfTrunc", "halfEven"];

const ZERO_CHAR_CODE = 48;

type UnsignedMode = "zero" | "infinity" | "half-zero" | "half-infinity" | "half-even";

type HalfOrder = -1 | 0 | 1;

function unsignedMode(mode: CrRoundingMode, negative: boolean): UnsignedMode {
  switch (mode) {
    case "ceil":
      return negative ? "zero" : "infinity";
    case "floor":
      return negative ? "infinity" : "zero";
    case "expand":
      return "infinity";
    case "trunc":
      return "zero";
    case "halfCeil":
      return negative ? "half-zero" : "half-infinity";
    case "halfFloor":
      return negative ? "half-infinity" : "half-zero";
    case "halfExpand":
      return "half-infinity";
    case "halfTrunc":
      return "half-zero";
    case "halfEven":
      return "half-even";
  }
}

function roundsUp(mode: UnsignedMode, half: HalfOrder, oddLast: boolean): boolean {
  switch (mode) {
    case "zero":
      return false;
    case "infinity":
      return true;
    case "half-zero":
      return half > 0;
    case "half-infinity":
      return half >= 0;
    case "half-even":
      return half > 0 || (half === 0 && oddLast);
  }
}

function incrementDigits(digits: string): string {
  let index = digits.length - 1;
  while (index >= 0 && digits[index] === "9") index--;
  if (index < 0) return `1${"0".repeat(digits.length)}`;

  return digits.slice(0, index) + String.fromCharCode(digits.charCodeAt(index) + 1) + "0".repeat(digits.length - 1 - index);
}

function tenFactorsOf(increment: number): number {
  let tens = 0;
  for (let rest = increment; rest > 1 && rest % 10 === 0; rest /= 10) tens++;

  return tens;
}

function discardedVersusHalf(digits: string, keep: number): HalfOrder {
  if (keep < 0) return -1;
  const first = digits.charCodeAt(keep) - ZERO_CHAR_CODE;
  if (first !== 5) return first > 5 ? 1 : -1;

  return keep + 1 < digits.length ? 1 : 0;
}

function remainderVersusHalf(remainder: bigint, divisor: bigint): HalfOrder {
  const twice = 2n * remainder;
  if (twice === divisor) return 0;

  return twice > divisor ? 1 : -1;
}

function endsOdd(digits: string): boolean {
  return digits !== "" && (digits.charCodeAt(digits.length - 1) - ZERO_CHAR_CODE) % 2 === 1;
}

function roundToIncrement(decimal: CrDecimal, magnitude: number, mode: CrRoundingMode, increment: number): CrDecimal {
  const step = BigInt(increment);
  let numerator = BigInt(decimal.digits);
  let denominator = step;
  if (decimal.exponent >= magnitude) numerator *= 10n ** BigInt(decimal.exponent - magnitude);
  else denominator *= 10n ** BigInt(magnitude - decimal.exponent);

  let quotient = numerator / denominator;
  const remainder = numerator % denominator;
  if (remainder !== 0n && roundsUp(unsignedMode(mode, decimal.negative), remainderVersusHalf(remainder, denominator), quotient % 2n === 1n)) {
    quotient += 1n;
  }

  return makeDecimal(decimal.negative, (quotient * step).toString(), magnitude);
}

export function roundDecimal(decimal: CrDecimal, magnitude: number, mode: CrRoundingMode, increment = 1): CrDecimal {
  const tens = tenFactorsOf(increment);
  const scaledMagnitude = magnitude + tens;
  const scaledIncrement = increment / 10 ** tens;
  if (decimal.digits === "" || (scaledIncrement === 1 && decimal.exponent >= scaledMagnitude)) return decimal;
  if (scaledIncrement !== 1) return roundToIncrement(decimal, scaledMagnitude, mode, scaledIncrement);

  const keep = decimal.digits.length - (scaledMagnitude - decimal.exponent);
  const kept = keep > 0 ? decimal.digits.slice(0, keep) : "";
  const half = discardedVersusHalf(decimal.digits, keep);
  const up = roundsUp(unsignedMode(mode, decimal.negative), half, endsOdd(kept));

  return makeDecimal(decimal.negative, up ? incrementDigits(kept || "0") : kept, scaledMagnitude);
}
