import {isAlphaCode, isDigitCode} from "../../reconciler/style/text-scan.js";
import {codePoints, fromCodePoints} from "./code-points.js";

const BASE = 36;
const MIN_THRESHOLD = 1;
const MAX_THRESHOLD = 26;
const SKEW = 38;
const DAMP = 700;
const INITIAL_CODE_POINT = 0x80;
const INITIAL_BIAS = 72;
const MAX_INTEGER = 0x7fffffff;

function threshold(position: number, bias: number): number {
  if (position <= bias) return MIN_THRESHOLD;

  return position >= bias + MAX_THRESHOLD ? MAX_THRESHOLD : position - bias;
}

function adaptBias(delta: number, pointCount: number, firstTime: boolean): number {
  let scaled = Math.floor(delta / (firstTime ? DAMP : 2));
  scaled += Math.floor(scaled / pointCount);
  let position = 0;
  while (scaled > ((BASE - MIN_THRESHOLD) * MAX_THRESHOLD) >> 1) {
    scaled = Math.floor(scaled / (BASE - MIN_THRESHOLD));
    position += BASE;
  }

  return position + Math.floor(((BASE - MIN_THRESHOLD + 1) * scaled) / (scaled + SKEW));
}

function encodeDigit(digit: number): string {
  return String.fromCharCode(digit < 26 ? 0x61 + digit : 0x16 + digit);
}

function decodeDigit(codePoint: number): number {
  if (isDigitCode(codePoint)) return codePoint - 0x16;

  if (isAlphaCode(codePoint)) return (codePoint | 0x20) - 0x61;

  return -1;
}

function encodeVariableInteger(delta: number, bias: number): string {
  let encoded = "";
  let remainder = delta;
  for (let position = BASE; ; position += BASE) {
    const limit = threshold(position, bias);
    if (remainder < limit) break;

    encoded += encodeDigit(limit + ((remainder - limit) % (BASE - limit)));
    remainder = Math.floor((remainder - limit) / (BASE - limit));
  }

  return encoded + encodeDigit(remainder);
}

function smallestCodePointFrom(points: readonly number[], floor: number): number {
  let smallest = Number.POSITIVE_INFINITY;
  for (const point of points) if (point >= floor && point < smallest) smallest = point;

  return smallest;
}

export function punycodeEncode(input: string): string {
  const points = codePoints(input);
  let output = fromCodePoints(points.filter((point) => point < 0x80));
  const basicCount = output.length;
  let handled = basicCount;
  let codePoint = INITIAL_CODE_POINT;
  let delta = 0;
  let bias = INITIAL_BIAS;
  if (basicCount > 0) output += "-";

  while (handled < points.length) {
    const next = smallestCodePointFrom(points, codePoint);
    delta += (next - codePoint) * (handled + 1);
    codePoint = next;
    for (const point of points) {
      if (point < codePoint) delta++;
      if (point !== codePoint) continue;

      output += encodeVariableInteger(delta, bias);
      bias = adaptBias(delta, handled + 1, handled === basicCount);
      delta = 0;
      handled++;
    }
    delta++;
    codePoint++;
  }

  return output;
}

function basicCodePoints(input: string, delimiter: number): number[] | null {
  const output: number[] = [];
  for (let index = 0; index < delimiter; index++) {
    const codePoint = input.charCodeAt(index);
    if (codePoint >= 0x80) return null;

    output.push(codePoint);
  }

  return output;
}

function isInvalidCodePoint(codePoint: number): boolean {
  return codePoint > 0x10ffff || (codePoint >= 0xd800 && codePoint <= 0xdfff);
}

export function punycodeDecode(input: string): string | null {
  const delimiter = input.lastIndexOf("-");
  const output = basicCodePoints(input, delimiter);
  if (output === null) return null;

  let codePoint = INITIAL_CODE_POINT;
  let bias = INITIAL_BIAS;
  let index = 0;
  for (let cursor = delimiter + 1; cursor < input.length; ) {
    const previousIndex = index;
    let weight = 1;
    for (let position = BASE; ; position += BASE) {
      const digit = cursor < input.length ? decodeDigit(input.charCodeAt(cursor++)) : -1;
      if (digit < 0 || index > MAX_INTEGER) return null;

      index += digit * weight;
      const limit = threshold(position, bias);
      if (digit < limit) break;

      weight *= BASE - limit;
    }
    bias = adaptBias(index - previousIndex, output.length + 1, previousIndex === 0);
    codePoint += Math.floor(index / (output.length + 1));
    index %= output.length + 1;
    if (isInvalidCodePoint(codePoint)) return null;

    output.splice(index++, 0, codePoint);
  }

  return fromCodePoints(output);
}
