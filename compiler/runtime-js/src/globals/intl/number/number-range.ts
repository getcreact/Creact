import {sameDecimal, toDecimal} from "./decimal.js";
import {formatNumeric, joinFormatted, mergeRangeLiterals, outerAffixes} from "./number-parts.js";
import type {CrNumeric, Formatted, NumberLayout} from "./types.js";
import {sameParts, tagParts} from "../parts.js";
import {pluralRange} from "../plural/plural-rule-tables.js";
import type {Part, RangePart} from "../types.js";

const LEADING_SPACE = /^\s/;
const TRAILING_SPACE = /\s$/;

function codePointCount(parts: readonly Part[]): number {
  let count = 0;
  for (const part of parts) count += [...part.value].length;

  return count;
}

function sameValue(a: CrNumeric, b: CrNumeric): boolean {
  if (typeof a === "number" || typeof b === "number") {
    return typeof a === "number" && typeof b === "number" && (a === b || (Number.isNaN(a) && Number.isNaN(b)));
  }

  return sameDecimal(a, b);
}

function isNaNValue(x: CrNumeric): boolean {
  return typeof x === "number" && Number.isNaN(x);
}

function rangeInfix(layout: NumberLayout, start: Formatted, middleCodePoints: number, collapse: boolean): string {
  const infix = layout.data.rangeSeparator;
  if (!start.hasExponent && (collapse || middleCodePoints === 0)) return infix;
  const lead = LEADING_SPACE.test(infix) ? "" : " ";
  const trail = TRAILING_SPACE.test(infix) ? "" : " ";

  return `${lead}${infix}${trail}`;
}

export function formatRangeParts(layout: NumberLayout, start: unknown, end: unknown): RangePart[] {
  if (start === undefined || end === undefined) throw new TypeError("start and end are required");
  const x = toDecimal(start);
  const y = toDecimal(end);
  if (isNaNValue(x) || isNaNValue(y)) throw new RangeError("Invalid number range");

  const first = formatNumeric(layout, x);
  const second = formatNumeric(layout, y);
  if (sameValue(first.rounded, second.rounded)) {
    return tagParts(joinFormatted(formatNumeric(layout, x, true)), "shared");
  }

  const [outerPrefix, outerSuffix] = outerAffixes(first, pluralRange(layout.dataKey, first.category, second.category));
  const [firstPrefix, firstSuffix] = first.middle;
  const [secondPrefix, secondSuffix] = second.middle;
  const middleCodePoints = codePointCount(firstPrefix) + codePointCount(firstSuffix);
  const collapse = sameParts(firstPrefix, secondPrefix) && sameParts(firstSuffix, secondSuffix) && middleCodePoints > 1;
  const infix = rangeInfix(layout, first, middleCodePoints, collapse);

  return mergeRangeLiterals([
    ...tagParts(outerPrefix, "shared"),
    ...(collapse ? [...tagParts(firstPrefix, "shared"), ...tagParts(first.core, "startRange")] : tagParts([...firstPrefix, ...first.core, ...firstSuffix], "startRange")),
    {type: "literal", value: infix, source: "shared"},
    ...(collapse ? [...tagParts(second.core, "endRange"), ...tagParts(firstSuffix, "shared")] : tagParts([...secondPrefix, ...second.core, ...secondSuffix], "endRange")),
    ...tagParts(outerSuffix, "shared"),
  ]);
}
