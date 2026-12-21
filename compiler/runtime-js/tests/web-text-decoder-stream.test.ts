import {describe, expect, test} from "bun:test";

import {CrTextDecoder} from "../src/globals/encoding/text-codecs.js";
import {utf8Encode} from "../src/globals/encoding/utf8.js";

function bytes(...values: number[]): Uint8Array {
  return new Uint8Array(values);
}

function decodeByteByByte(decoder: CrTextDecoder, input: Uint8Array): string {
  let out = "";

  for (let index = 0; index < input.length; index++) {
    out += decoder.decode(input.subarray(index, index + 1), {stream: true});
  }

  return out + decoder.decode();
}

function decodeInTwo(decoder: CrTextDecoder | TextDecoder, input: Uint8Array, split: number): string {
  return decoder.decode(input.subarray(0, split), {stream: true}) + decoder.decode(input.subarray(split));
}

describe("CrTextDecoder streaming", () => {
  test("carries partial sequences across byte-sized chunks", () => {
    expect(decodeByteByByte(new CrTextDecoder(), utf8Encode("a€😀b"))).toBe("a€😀b");
  });

  test("matches the native decoder for every split point", () => {
    const input = utf8Encode("\ufeffxé€😀\ud800y");

    for (let split = 3; split <= input.length; split++) {
      expect(decodeInTwo(new CrTextDecoder(), input, split)).toBe(decodeInTwo(new TextDecoder(), input, split));
    }
  });

  test("emits a character as soon as a chunk completes it", () => {
    const decoder = new CrTextDecoder();
    const emoji = utf8Encode("😀");
    expect(decoder.decode(emoji.subarray(0, 3), {stream: true})).toBe("");
    expect(decoder.decode(emoji.subarray(3), {stream: true})).toBe("😀");
    expect(decoder.decode()).toBe("");
  });

  test("strips a BOM after an empty first chunk, as the spec says and bun does not", () => {
    const decoder = new CrTextDecoder();
    expect(decoder.decode(new Uint8Array(0), {stream: true})).toBe("");
    expect(decoder.decode(bytes(0xef, 0xbb, 0xbf, 0x61))).toBe("a");
  });

  test("strips a BOM split across chunks", () => {
    const decoder = new CrTextDecoder();
    expect(decoder.decode(bytes(0xef, 0xbb), {stream: true})).toBe("");
    expect(decoder.decode(bytes(0xbf, 0x61))).toBe("a");
  });

  test("flushes a truncated sequence as U+FFFD", () => {
    const decoder = new CrTextDecoder();
    expect(decoder.decode(bytes(0xe2, 0x82), {stream: true})).toBe("");
    expect(decoder.decode()).toBe("\ufffd");
  });
});

describe("CrTextDecoder fatal mode", () => {
  test.each([[[0xff]], [[0xe2, 0x82]], [[0xed, 0xa0, 0x80]]])("throws a TypeError on %p", (input) => {
    expect(() => new CrTextDecoder("utf-8", {fatal: true}).decode(new Uint8Array(input))).toThrow(TypeError);
  });

  test("decodes well-formed input after an error", () => {
    const decoder = new CrTextDecoder("utf-8", {fatal: true});
    expect(() => decoder.decode(bytes(0xff))).toThrow(TypeError);
    expect(decoder.decode(bytes(0x6f, 0x6b))).toBe("ok");
  });

  test("throws when a stream ends in a truncated sequence, then decodes cleanly", () => {
    const decoder = new CrTextDecoder("utf-8", {fatal: true});
    decoder.decode(bytes(0xe2), {stream: true});
    expect(() => decoder.decode()).toThrow(TypeError);
    expect(decoder.decode(bytes(0x61))).toBe("a");
  });

  test("starts clean with BOM handling after an error inside a stream", () => {
    const decoder = new CrTextDecoder("utf-8", {fatal: true});
    expect(decoder.decode(bytes(0xe2, 0x82), {stream: true})).toBe("");
    expect(() => decoder.decode(bytes(0x41), {stream: true})).toThrow(TypeError);
    expect(decoder.decode(bytes(0xef, 0xbb, 0xbf, 0x41))).toBe("A");
  });
});
