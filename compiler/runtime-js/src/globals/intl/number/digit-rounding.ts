import {magnitudeOf} from "./decimal.js";
import {roundDecimal} from "./decimal-rounding.js";
import type {CrDecimal, CrDigitOptions, CrRounded} from "./types.js";

interface RawRounded extends CrRounded {
  readonly roundingMagnitude: number;
}

function toRawPrecision(x: CrDecimal, digits: CrDigitOptions): RawRounded {
  const {minimumSignificantDigits: minimumPrecision, maximumSignificantDigits: maximumPrecision} = digits;
  if (x.digits === "") return {value: x, fractionDigits: minimumPrecision - 1, roundingMagnitude: 1 - maximumPrecision};
  const value = roundDecimal(x, magnitudeOf(x) - maximumPrecision + 1, digits.roundingMode);
  const magnitude = magnitudeOf(value);

  return {
    value,
    fractionDigits: Math.max(0, minimumPrecision - 1 - magnitude, -value.exponent),
    roundingMagnitude: magnitude - maximumPrecision + 1,
  };
}

function toRawFixed(x: CrDecimal, digits: CrDigitOptions): RawRounded {
  const value = roundDecimal(x, -digits.maximumFractionDigits, digits.roundingMode, digits.roundingIncrement);

  return {
    value,
    fractionDigits: Math.max(digits.minimumFractionDigits, -value.exponent),
    roundingMagnitude: -digits.maximumFractionDigits,
  };
}

function roundRaw(x: CrDecimal, digits: CrDigitOptions): RawRounded {
  switch (digits.roundingType) {
    case "significantDigits":
      return toRawPrecision(x, digits);
    case "fractionDigits":
      return toRawFixed(x, digits);
    default: {
      const significant = toRawPrecision(x, digits);
      const fixed = toRawFixed(x, digits);
      const significantIsMorePrecise = significant.roundingMagnitude <= fixed.roundingMagnitude;

      return (digits.roundingType === "morePrecision") === significantIsMorePrecise ? significant : fixed;
    }
  }
}

export function roundNumeric(x: CrDecimal, digits: CrDigitOptions): CrRounded {
  const result = roundRaw(x, digits);
  if (digits.trailingZeroDisplay === "stripIfInteger" && result.value.exponent >= 0) {
    return {value: result.value, fractionDigits: 0};
  }

  return result;
}
