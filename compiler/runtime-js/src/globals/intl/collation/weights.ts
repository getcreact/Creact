import {CaseLevel, type CollationElements, type CollationGroup, Tertiary} from "./types.js";

export const ELEMENT_SIZE = 5;
export const STEP = 16;
export const UNLISTED = 0x100000;
export const COMMON = 32;
export const MARK = /^\p{M}$/u;
export const DECIMAL_DIGIT = /^\p{Nd}$/u;

export function plainElement(group: CollationGroup, primary: number): CollationElements {
  return [group, primary, COMMON, Tertiary.Lower, CaseLevel.Lower];
}

export function unlistedElement(group: CollationGroup, codePoint: number): CollationElements {
  return plainElement(group, UNLISTED + codePoint * STEP);
}
