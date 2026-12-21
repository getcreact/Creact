import {CaseLevel, CollationGroup, Tertiary} from "./types.js";
import {COMMON, DECIMAL_DIGIT} from "./weights.js";

const MAX_DIGIT_COUNT = 0xffff;

export function digitValue(codePoint: number): number {
  let steps = 0;
  while (steps < 9 && DECIMAL_DIGIT.test(String.fromCodePoint(codePoint - steps - 1))) steps++;

  return steps;
}

function significantDigits(text: string, start: number): {digits: number[]; end: number} {
  const digits: number[] = [];
  let index = start;
  while (index < text.length) {
    const codePoint = text.codePointAt(index) ?? 0;
    const character = String.fromCodePoint(codePoint);
    if (!DECIMAL_DIGIT.test(character)) break;

    const value = digitValue(codePoint);
    if (value !== 0 || digits.length > 0) digits.push(value);
    index += character.length;
  }

  return {digits, end: index};
}

export function appendNumericRun(text: string, start: number, out: number[]): number {
  const {digits, end} = significantDigits(text, start);
  if (digits.length === 0) digits.push(0);

  out.push(CollationGroup.Digit, Math.min(digits.length, MAX_DIGIT_COUNT), COMMON, Tertiary.Lower, CaseLevel.Lower);
  for (const digit of digits) out.push(CollationGroup.Digit, digit, COMMON, Tertiary.Lower, CaseLevel.Lower);

  return end;
}
