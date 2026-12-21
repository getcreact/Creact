import {describe, expect, test} from "bun:test";

import {latin1Decode, utf8Decode} from "../src/globals/encoding/decoders.js";
import {CrTextDecoder} from "../src/globals/encoding/text-codecs.js";
import {utf8Encode} from "../src/globals/encoding/utf8.js";

const SINK_CHUNK = 0x2000;

const MALFORMED: number[][] = [
  [0xff],
  [0xc0, 0x80],
  [0xe0, 0x80, 0x80],
  [0xed, 0xa0, 0x80],
  [0xf4, 0x90, 0x80, 0x80],
  [0xf0, 0x9f, 0x98],
  [0x61, 0xe2, 0x82],
  [0xe2, 0x28, 0xa1],
  [0x80, 0x80, 0x41],
  [0xf8, 0x88, 0x80, 0x80, 0x80],
  [0xc2],
  [0xc2, 0x41],
  [0xe1, 0x80, 0xe2, 0xf0, 0x91, 0x92, 0xf1, 0xbf, 0x41],
];

describe("utf8Decode", () => {
  test.each(["hello", "日本語", "😀", "\ufeffbom"])("round trips %p, keeping a BOM", (text) => {
    expect(utf8Decode(utf8Encode(text))).toBe(text);
  });

  test.each(MALFORMED.map((input): [string, number[]] => [input.map((byte) => byte.toString(16)).join(" "), input]))(
    "replaces the malformed bytes %s like the native decoder",
    (_, input) => {
      const bytes = new Uint8Array(input);
      expect(utf8Decode(bytes)).toBe(new TextDecoder("utf-8", {ignoreBOM: true}).decode(bytes));
    },
  );

  test("keeps the ASCII bytes after a broken sequence", () => {
    expect(utf8Decode(new Uint8Array([0xe2, 0x82, 0x41, 0x42, 0xc3]))).toBe("\ufffdAB\ufffd");
  });
});

describe("utf8Decode across the string chunk size", () => {
  test.each([SINK_CHUNK - 2, SINK_CHUNK - 1, SINK_CHUNK])("round trips a 4-byte character after %p ASCII bytes", (lead) => {
    const text = `${"a".repeat(lead)}😀${"b".repeat(10)}`;
    expect(utf8Decode(utf8Encode(text))).toBe(text);
  });

  test.each([SINK_CHUNK - 2, SINK_CHUNK - 1, SINK_CHUNK])("CrTextDecoder round trips a 4-byte character after %p ASCII bytes", (lead) => {
    const text = `${"a".repeat(lead)}😀${"b".repeat(10)}`;
    expect(new CrTextDecoder().decode(utf8Encode(text))).toBe(text);
  });

  test("round trips long ASCII runs around other characters", () => {
    const text = `${"x".repeat(SINK_CHUNK * 2 + 5)}é${"y".repeat(SINK_CHUNK)}€`;
    expect(utf8Decode(utf8Encode(text))).toBe(text);
  });

  test("CrTextDecoder round trips long ASCII runs around other characters", () => {
    const text = `${"x".repeat(SINK_CHUNK * 2 + 5)}é${"y".repeat(SINK_CHUNK)}€`;
    expect(new CrTextDecoder().decode(utf8Encode(text))).toBe(text);
  });
});

describe("latin1Decode", () => {
  test("maps every byte to the code unit of the same value across chunk borders", () => {
    const input = new Uint8Array(SINK_CHUNK * 2 + 3).map((_, index) => index % 256);
    const text = latin1Decode(input);
    expect(text.length).toBe(input.length);
    expect(Array.from(text, (character) => character.charCodeAt(0))).toEqual(Array.from(input));
  });
});
