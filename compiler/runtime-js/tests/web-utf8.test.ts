import {describe, expect, test} from "bun:test";

import {utf8Decode} from "../src/globals/encoding/decoders.js";
import {utf8Encode, utf8Length, writeUtf8} from "../src/globals/encoding/utf8.js";

const SAMPLES = [
  "",
  "hello",
  "héllo wörld",
  "€ 100",
  "日本語のテキスト",
  "emoji 😀🎉 and 𝔘𝔫𝔦𝔠𝔬𝔡𝔢",
  "\u0000\u007f\u0080\u07ff\u0800\uffff",
  "\ud800",
  "a\udc00b",
  "\ud83d",
  "x😀\ud83dy",
  "ascii then é",
  "é then ascii",
  "a€b😀c",
  "tail \ud800",
  "\ufeffbom",
];

describe("utf8Encode", () => {
  test.each(SAMPLES.map((text): [string] => [text]))("encodes %p like the native TextEncoder", (text) => {
    expect(utf8Encode(text)).toEqual(new TextEncoder().encode(text));
  });

  test.each(["ascii", "ascii é"])("returns %p in a buffer of exactly the encoded size", (text) => {
    const encoded = utf8Encode(text);
    expect(encoded.byteLength).toBe(encoded.buffer.byteLength);
    expect(encoded.byteOffset).toBe(0);
  });

  test("large strings round-trip through utf8Decode", () => {
    const text = "abc€😀".repeat(20000);
    expect(utf8Decode(utf8Encode(text))).toBe(text);
  });
});

describe("utf8Length", () => {
  test.each(["", "plain ascii", "é", "€", "😀", "a\ud800b", "\udc00", "mix é€😀 end"])("counts %p like the native encoder", (text) => {
    expect(utf8Length(text)).toBe(new TextEncoder().encode(text).length);
  });

  test("can start counting at a later code unit", () => {
    expect(utf8Length("abc€d", 3)).toBe(4);
  });

  test("counts nothing from the end of the string", () => {
    expect(utf8Length("abc", 3)).toBe(0);
  });
});

describe("writeUtf8", () => {
  test("returns the offset after a 1 to 4 byte code point", () => {
    const out = new Uint8Array(12);
    let at = 1;
    const ends: number[] = [];

    for (const codePoint of [0x41, 0xe9, 0x20ac, 0x1f600]) {
      at = writeUtf8(out, at, codePoint);
      ends.push(at);
    }

    expect(ends).toEqual([2, 4, 7, 11]);
  });

  test("writes the encoded bytes at the offset", () => {
    const out = new Uint8Array(12);
    let at = 1;

    for (const codePoint of [0x41, 0xe9, 0x20ac, 0x1f600]) {
      at = writeUtf8(out, at, codePoint);
    }

    expect(out.subarray(1, 11)).toEqual(new TextEncoder().encode("Aé€😀"));
  });
});
