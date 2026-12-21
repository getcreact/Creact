import {isAlphaCode} from "../../reconciler/style/text-scan.js";
import {BACKSLASH, COLON, NUMBER_SIGN, QUESTION_MARK, SLASH, VERTICAL_LINE} from "./code-points.js";
import {pathSegments} from "./record.js";
import type {UrlRecord} from "./types.js";

export function isWindowsDriveLetter(segment: string): boolean {
  return segment.length === 2 && isAlphaCode(segment.charCodeAt(0)) && (segment[1] === ":" || segment[1] === "|");
}

function isNormalizedWindowsDriveLetter(segment: string): boolean {
  return isWindowsDriveLetter(segment) && segment[1] === ":";
}

export function startsWithWindowsDriveLetter(input: readonly number[], start: number): boolean {
  const remaining = input.length - start;
  if (remaining < 2 || !isAlphaCode(input[start]) || (input[start + 1] !== COLON && input[start + 1] !== VERTICAL_LINE)) return false;

  const third = input[start + 2];

  return remaining === 2 || third === SLASH || third === BACKSLASH || third === QUESTION_MARK || third === NUMBER_SIGN;
}

export function firstDriveLetterSegment(path: readonly string[]): string | null {
  return path.length > 0 && isNormalizedWindowsDriveLetter(path[0]) ? path[0] : null;
}

export function isSingleDotSegment(segment: string): boolean {
  return segment === "." || segment.toLowerCase() === "%2e";
}

export function isDoubleDotSegment(segment: string): boolean {
  const lower = segment.toLowerCase();

  return lower === ".." || lower === ".%2e" || lower === "%2e." || lower === "%2e%2e";
}

export function shortenPath(url: UrlRecord): void {
  const path = pathSegments(url);
  if (url.scheme === "file" && path.length === 1 && isNormalizedWindowsDriveLetter(path[0])) return;

  path.pop();
}
