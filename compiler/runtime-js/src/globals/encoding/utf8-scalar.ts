import type {StringSink} from "./string-sink.js";
import {isSurrogate, scalarSize} from "./utf8.js";

export const NOT_WHOLE = -1;

function isContinuation(byte: number): boolean {
  return (byte & 0xc0) === 0x80;
}

function twoByteScalar(bytes: Uint8Array, at: number): number {
  const second = bytes[at + 1];

  return isContinuation(second) ? ((bytes[at] & 0x1f) << 6) | (second & 0x3f) : NOT_WHOLE;
}

function threeByteScalar(bytes: Uint8Array, at: number): number {
  const second = bytes[at + 1];
  const third = bytes[at + 2];
  const codePoint = ((bytes[at] & 0xf) << 12) | ((second & 0x3f) << 6) | (third & 0x3f);
  const valid = isContinuation(second) && isContinuation(third) && codePoint >= 0x800 && !isSurrogate(codePoint);

  return valid ? codePoint : NOT_WHOLE;
}

function fourByteScalar(bytes: Uint8Array, at: number): number {
  const second = bytes[at + 1];
  const third = bytes[at + 2];
  const fourth = bytes[at + 3];
  const codePoint = ((bytes[at] & 0x7) << 18) | ((second & 0x3f) << 12) | ((third & 0x3f) << 6) | (fourth & 0x3f);
  const valid = isContinuation(second) && isContinuation(third) && isContinuation(fourth) && codePoint >= 0x10000 && codePoint <= 0x10ffff;

  return valid ? codePoint : NOT_WHOLE;
}

export function wholeScalarAt(bytes: Uint8Array, at: number): number {
  const lead = bytes[at];
  const remaining = bytes.length - at;
  if (lead >= 0xc2 && lead <= 0xdf && remaining >= 2) return twoByteScalar(bytes, at);

  if (lead >= 0xe0 && lead <= 0xef && remaining >= 3) return threeByteScalar(bytes, at);

  if (lead >= 0xf0 && lead <= 0xf4 && remaining >= 4) return fourByteScalar(bytes, at);

  return NOT_WHOLE;
}

export function pushWellFormed(bytes: Uint8Array, from: number, out: StringSink): number {
  let at = from;
  while (at < bytes.length) {
    if (bytes[at] < 0x80) {
      at = out.pushAsciiRun(bytes, at);
      continue;
    }
    const scalar = wholeScalarAt(bytes, at);
    if (scalar === NOT_WHOLE) break;

    out.push(scalar);
    at += scalarSize(scalar);
  }

  return at;
}
