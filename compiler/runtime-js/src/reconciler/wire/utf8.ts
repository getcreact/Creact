import type {CrNativeUtf8Put, CrUtf8Encoder, CrUtf8Writer} from "./types.js";

const NATIVE_UTF8_MIN_LENGTH = 8;

function isHighSurrogate(code: number): boolean {
  return code >= 0xd800 && code <= 0xdbff;
}

function isLowSurrogate(code: number): boolean {
  return code >= 0xdc00 && code <= 0xdfff;
}

function surrogatePairAt(text: string, index: number): number | null {
  const high = text.charCodeAt(index);
  if (!isHighSurrogate(high) || index + 1 >= text.length) return null;

  const low = text.charCodeAt(index + 1);

  return isLowSurrogate(low) ? 0x10000 + ((high - 0xd800) << 10) + (low - 0xdc00) : null;
}

function putTwoBytes(out: Uint8Array, at: number, code: number): number {
  out[at] = 0xc0 | (code >> 6);
  out[at + 1] = 0x80 | (code & 0x3f);

  return at + 2;
}

function putThreeBytes(out: Uint8Array, at: number, code: number): number {
  out[at] = 0xe0 | (code >> 12);
  out[at + 1] = 0x80 | ((code >> 6) & 0x3f);
  out[at + 2] = 0x80 | (code & 0x3f);

  return at + 3;
}

function putFourBytes(out: Uint8Array, at: number, code: number): number {
  out[at] = 0xf0 | (code >> 18);
  out[at + 1] = 0x80 | ((code >> 12) & 0x3f);
  out[at + 2] = 0x80 | ((code >> 6) & 0x3f);
  out[at + 3] = 0x80 | (code & 0x3f);

  return at + 4;
}

function encodeUtf8Into(text: string, out: Uint8Array, at: number): number {
  let cursor = at;
  for (let i = 0; i < text.length; i++) {
    const code = text.charCodeAt(i);
    const pair = code >= 0x800 ? surrogatePairAt(text, i) : null;
    if (code < 0x80) out[cursor++] = code;
    else if (code < 0x800) cursor = putTwoBytes(out, cursor, code);
    else if (pair === null) cursor = putThreeBytes(out, cursor, code);
    else {
      cursor = putFourBytes(out, cursor, pair);
      i++;
    }
  }

  return cursor - at;
}

function platformEncoder(): CrUtf8Encoder | null {
  const Encoder = (globalThis as Record<string, unknown>).TextEncoder as (new () => CrUtf8Encoder) | undefined;
  if (typeof Encoder !== "function") return null;

  const encoder = new Encoder();

  return typeof encoder.encodeInto === "function" ? encoder : null;
}

function platformUtf8Writer(): CrUtf8Writer {
  const encoder = platformEncoder();
  if (!encoder) return encodeUtf8Into;

  return (text, out, at) => encoder.encodeInto(text, out.subarray(at, at + text.length * 4 + 4)).written ?? 0;
}

export function createUtf8Writer(nativePut: CrNativeUtf8Put | null): CrUtf8Writer {
  if (!nativePut) return platformUtf8Writer();

  return (text, out, at) => {
    if (text.length >= NATIVE_UTF8_MIN_LENGTH) {
      const written = nativePut(at, text);
      if (written >= 0) return written;
    }

    return encodeUtf8Into(text, out, at);
  };
}
