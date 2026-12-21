import {afterEach, describe, expect, test} from "bun:test";

import type {CrUtf8Writer} from "../src/reconciler/wire/types.js";
import {createUtf8Writer} from "../src/reconciler/wire/utf8.js";

const g = globalThis as {TextEncoder?: unknown};
const savedTextEncoder = g.TextEncoder as typeof TextEncoder;

afterEach(() => {
  g.TextEncoder = savedTextEncoder;
});

function countingTextEncoder(): {calls: number} {
  const seen = {calls: 0};
  g.TextEncoder = class {
    private readonly real = new savedTextEncoder();

    encodeInto(source: string, destination: Uint8Array): {written?: number} {
      seen.calls++;

      return this.real.encodeInto(source, destination);
    }
  };

  return seen;
}

function written(write: CrUtf8Writer, s: string, at = 0): number[] {
  const out = new Uint8Array(64);
  const length = write(s, out, at);

  return Array.from(out.subarray(at, at + length));
}

function utf8(s: string): number[] {
  return Array.from(new savedTextEncoder().encode(s));
}

function threeByteUnits(s: string): number[] {
  const bytes: number[] = [];
  for (let i = 0; i < s.length; i++) {
    const c = s.charCodeAt(i);
    bytes.push(0xe0 | (c >> 12), 0x80 | ((c >> 6) & 0x3f), 0x80 | (c & 0x3f));
  }

  return bytes;
}

const NO_NATIVE_PUT = (): number => -1;

describe("the wire UTF-8 writer on the engine", () => {
  test("encodes strings itself and never goes through TextEncoder", () => {
    const encoder = countingTextEncoder();
    const write = createUtf8Writer(NO_NATIVE_PUT);
    written(write, "box");
    written(write, "a much longer class name");

    expect(encoder.calls).toBe(0);
  });

  test.each(["box", "a much longer class name"])("encodes %p as UTF-8", (text) => {
    expect(written(createUtf8Writer(NO_NATIVE_PUT), text)).toEqual(utf8(text));
  });

  test.each(["a", "é", "€", "\u{1f600}", "aé€\u{1f600}"])("encodes %p like TextEncoder", (text) => {
    expect(written(createUtf8Writer(NO_NATIVE_PUT), text, 3)).toEqual(utf8(text));
  });

  test.each(["\ud800", "\udc00\ud83d"])("writes the lone surrogates in %p in their three-byte form", (text) => {
    expect(written(createUtf8Writer(NO_NATIVE_PUT), text)).toEqual(threeByteUnits(text));
  });

  test("hands only long strings to the native writer", () => {
    const puts: [number, string][] = [];
    const write = createUtf8Writer((at, text) => {
      puts.push([at, text]);

      return text.length;
    });
    const out = new Uint8Array(64);
    write("short", out, 0);
    write("long enough", out, 8);

    expect(puts).toEqual([[8, "long enough"]]);
  });

  test("returns the byte count the native writer reports", () => {
    const write = createUtf8Writer((_, text) => text.length);

    expect(write("long enough", new Uint8Array(64), 8)).toBe(11);
  });
});

describe("the wire UTF-8 writer without a native writer", () => {
  test("uses the platform TextEncoder when there is one", () => {
    const encoder = countingTextEncoder();
    written(createUtf8Writer(null), "héllo");

    expect(encoder.calls).toBe(1);
  });

  test("encodes through the platform TextEncoder like it", () => {
    countingTextEncoder();

    expect(written(createUtf8Writer(null), "héllo")).toEqual(utf8("héllo"));
  });

  test("encodes by itself when there is no TextEncoder", () => {
    g.TextEncoder = undefined;
    const write = createUtf8Writer(null);

    expect(written(write, "héllo \u{1f600}")).toEqual(utf8("héllo \u{1f600}"));
  });
});
