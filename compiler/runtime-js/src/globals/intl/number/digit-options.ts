import {ROUNDING_MODES} from "./decimal-rounding.js";
import type {CrDigitOptions, Notation, RoundingPriority, RoundingType, TrailingZeroDisplay} from "./types.js";
import {numberOption, stringOption} from "../options.js";
import type {Options} from "../types.js";

export const DEFAULT_DIGITS: CrDigitOptions = {
  minimumIntegerDigits: 1,
  minimumFractionDigits: 0,
  maximumFractionDigits: 3,
  minimumSignificantDigits: 0,
  maximumSignificantDigits: 0,
  roundingIncrement: 1,
  roundingMode: "halfExpand",
  roundingType: "fractionDigits",
  computedRoundingPriority: "auto",
  trailingZeroDisplay: "auto",
};

export const NOTATIONS: readonly Notation[] = ["standard", "scientific", "engineering", "compact"];

const ROUNDING_INCREMENTS: readonly number[] = [1, 2, 5, 10, 20, 25, 50, 100, 200, 250, 500, 1000, 2000, 2500, 5000];
const ROUNDING_PRIORITIES: readonly RoundingPriority[] = ["auto", "morePrecision", "lessPrecision"];
const TRAILING_ZERO_DISPLAYS: readonly TrailingZeroDisplay[] = ["auto", "stripIfInteger"];

type SignificantRange = Pick<CrDigitOptions, "minimumSignificantDigits" | "maximumSignificantDigits">;
type FractionRange = Pick<CrDigitOptions, "minimumFractionDigits" | "maximumFractionDigits">;
type DigitRanges = SignificantRange & FractionRange;

const COMPACT_SIGNIFICANT_RANGE: SignificantRange = {
  minimumSignificantDigits: 1,
  maximumSignificantDigits: 2,
};

function significantRange(minimumRaw: unknown, maximumRaw: unknown): SignificantRange {
  if (minimumRaw === undefined && maximumRaw === undefined) {
    return {minimumSignificantDigits: 1, maximumSignificantDigits: 21};
  }
  const minimum = numberOption(minimumRaw, 1, 21, undefined, "minimumSignificantDigits") ?? 1;
  const maximum = numberOption(maximumRaw, minimum, 21, undefined, "maximumSignificantDigits") ?? 21;

  return {minimumSignificantDigits: minimum, maximumSignificantDigits: maximum};
}

function fractionRange(minimumRaw: unknown, maximumRaw: unknown, minimumDefault: number, maximumDefault: number): FractionRange {
  if (minimumRaw === undefined && maximumRaw === undefined) {
    return {minimumFractionDigits: minimumDefault, maximumFractionDigits: maximumDefault};
  }
  const minimum = numberOption(minimumRaw, 0, 100, undefined, "minimumFractionDigits");
  const maximum = numberOption(maximumRaw, 0, 100, undefined, "maximumFractionDigits") ?? Math.max(maximumDefault, minimum ?? 0);
  if (minimum === undefined) return {minimumFractionDigits: Math.min(minimumDefault, maximum), maximumFractionDigits: maximum};
  if (minimum > maximum) throw new RangeError("maximumFractionDigits value is out of range.");

  return {minimumFractionDigits: minimum, maximumFractionDigits: maximum};
}

function readRoundingIncrement(options: Options): number {
  const increment = numberOption(options.roundingIncrement, 1, 5000, undefined, "roundingIncrement") ?? 1;
  if (!ROUNDING_INCREMENTS.includes(increment)) {
    throw new RangeError("roundingIncrement value is out of range.");
  }

  return increment;
}

interface RawDigits {
  readonly minimumFractionDigits: unknown;
  readonly maximumFractionDigits: unknown;
  readonly minimumSignificantDigits: unknown;
  readonly maximumSignificantDigits: unknown;
}

function digitRanges(raw: RawDigits, needsSignificant: boolean, needsFraction: boolean, minimumFractionDefault: number, maximumFractionDefault: number): DigitRanges {
  if (!needsSignificant && !needsFraction) {
    return {minimumFractionDigits: 0, maximumFractionDigits: 0, ...COMPACT_SIGNIFICANT_RANGE};
  }
  const significant = needsSignificant ? significantRange(raw.minimumSignificantDigits, raw.maximumSignificantDigits) : {minimumSignificantDigits: 0, maximumSignificantDigits: 0};
  const fraction = needsFraction
    ? fractionRange(raw.minimumFractionDigits, raw.maximumFractionDigits, minimumFractionDefault, maximumFractionDefault)
    : {minimumFractionDigits: 0, maximumFractionDigits: 0};

  return {...fraction, ...significant};
}

function roundingTypeFor(priority: RoundingPriority, hasSignificant: boolean, compactDefault: boolean): RoundingType {
  if (compactDefault) return "morePrecision";
  if (priority !== "auto") return priority;

  return hasSignificant ? "significantDigits" : "fractionDigits";
}

function checkIncrementRounding(increment: number, roundingType: RoundingType, ranges: FractionRange): void {
  if (increment === 1) return;
  if (roundingType !== "fractionDigits") {
    throw new TypeError("roundingIncrement requires fraction-digit rounding");
  }
  if (ranges.maximumFractionDigits !== ranges.minimumFractionDigits) {
    throw new RangeError("roundingIncrement requires equal minimum and maximum fraction digits");
  }
}

export function readDigitOptions(options: Options, minimumFractionDefault: number, maximumFractionDefault: number, notation: string): CrDigitOptions {
  const minimumIntegerDigits = numberOption(options.minimumIntegerDigits, 1, 21, undefined, "minimumIntegerDigits") ?? 1;
  const raw: RawDigits = {
    minimumFractionDigits: options.minimumFractionDigits,
    maximumFractionDigits: options.maximumFractionDigits,
    minimumSignificantDigits: options.minimumSignificantDigits,
    maximumSignificantDigits: options.maximumSignificantDigits,
  };
  const roundingIncrement = readRoundingIncrement(options);
  const roundingMode = stringOption(options, "roundingMode", ROUNDING_MODES, "halfExpand");
  const roundingPriority = stringOption(options, "roundingPriority", ROUNDING_PRIORITIES, "auto");
  const trailingZeroDisplay = stringOption(options, "trailingZeroDisplay", TRAILING_ZERO_DISPLAYS, "auto");

  const hasSignificant = raw.minimumSignificantDigits !== undefined || raw.maximumSignificantDigits !== undefined;
  const hasFraction = raw.minimumFractionDigits !== undefined || raw.maximumFractionDigits !== undefined;
  const auto = roundingPriority === "auto";
  const needsSignificant = !auto || hasSignificant;
  const needsFraction = !auto || (!hasSignificant && (hasFraction || notation !== "compact"));
  const compactDefault = !needsSignificant && !needsFraction;
  const ranges = digitRanges(raw, needsSignificant, needsFraction, minimumFractionDefault, roundingIncrement !== 1 ? minimumFractionDefault : maximumFractionDefault);
  const roundingType = roundingTypeFor(roundingPriority, hasSignificant, compactDefault);
  checkIncrementRounding(roundingIncrement, roundingType, ranges);

  return {
    minimumIntegerDigits,
    ...ranges,
    roundingIncrement,
    roundingMode,
    roundingType,
    computedRoundingPriority: compactDefault ? "morePrecision" : roundingPriority,
    trailingZeroDisplay,
  };
}

export function resolvedDigits(digits: CrDigitOptions) {
  return {
    minimumIntegerDigits: digits.minimumIntegerDigits,
    ...(digits.roundingType !== "significantDigits" && {
      minimumFractionDigits: digits.minimumFractionDigits,
      maximumFractionDigits: digits.maximumFractionDigits,
    }),
    ...(digits.roundingType !== "fractionDigits" && {
      minimumSignificantDigits: digits.minimumSignificantDigits,
      maximumSignificantDigits: digits.maximumSignificantDigits,
    }),
  };
}

export function resolvedRounding(digits: CrDigitOptions) {
  return {
    roundingIncrement: digits.roundingIncrement,
    roundingMode: digits.roundingMode,
    roundingPriority: digits.computedRoundingPriority,
    trailingZeroDisplay: digits.trailingZeroDisplay,
  };
}
