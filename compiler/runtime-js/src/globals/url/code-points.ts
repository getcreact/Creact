import {isDigitCode} from "../../reconciler/style/text-scan.js";

export const EOF = -1;
export const SPACE = 0x20;
export const NUMBER_SIGN = 0x23;
export const PERCENT_SIGN = 0x25;
export const PLUS_SIGN = 0x2b;
export const HYPHEN = 0x2d;
export const FULL_STOP = 0x2e;
export const SLASH = 0x2f;
export const COLON = 0x3a;
export const QUESTION_MARK = 0x3f;
export const AT_SIGN = 0x40;
export const LEFT_BRACKET = 0x5b;
export const BACKSLASH = 0x5c;
export const RIGHT_BRACKET = 0x5d;
export const VERTICAL_LINE = 0x7c;

const FROM_CODE_POINTS_CHUNK = 4096;

export function codePoints(text: string): number[] {
  const points: number[] = [];
  for (const character of text) points.push(character.codePointAt(0) ?? 0);

  return points;
}

export function fromCodePoints(points: readonly number[]): string {
  let text = "";
  for (let start = 0; start < points.length; start += FROM_CODE_POINTS_CHUNK) {
    text += String.fromCodePoint(...points.slice(start, start + FROM_CODE_POINTS_CHUNK));
  }

  return text;
}

export function isAscii(text: string): boolean {
  for (let index = 0; index < text.length; index++) if (text.charCodeAt(index) > 0x7f) return false;

  return true;
}

export function isHexDigit(codePoint: number): boolean {
  return isDigitCode(codePoint) || (codePoint >= 0x41 && codePoint <= 0x46) || (codePoint >= 0x61 && codePoint <= 0x66);
}

export function hexValue(codePoint: number): number {
  return isDigitCode(codePoint) ? codePoint - 0x30 : (codePoint | 0x20) - 0x57;
}
