import {describe, expect, test} from "bun:test";

import {CrTextDecoder, CrTextEncoder, installEncoding} from "../src/globals/encoding/text-codecs.js";
import {utf8Encode, utf8Length} from "../src/globals/encoding/utf8.js";
import {thrown} from "./support/thrown.js";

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
  "\ufeffbom",
];

const DESTINATION_SIZES = [0, 1, 2, 3, 4, 5, 8, 64];

const encoder = new CrTextEncoder();

function wholeCharactersThatFit(text: string, size: number): {read: number; written: number} {
  let read = 0;
  let written = 0;

  for (const character of text) {
    const length = utf8Length(character);
    if (written + length > size) break;

    written += length;
    read += character.length;
  }

  return {read, written};
}

describe("CrTextEncoder.encode", () => {
  test.each(SAMPLES.map((text): [string] => [text]))("encodes %p like the native TextEncoder", (text) => {
    expect(Array.from(encoder.encode(text))).toEqual(Array.from(new TextEncoder().encode(text)));
  });

  test("reports utf-8 as its encoding", () => {
    expect(encoder.encoding).toBe("utf-8");
  });

  test("encodes nothing when called without input", () => {
    expect(encoder.encode()).toEqual(new Uint8Array(0));
  });

  test("encodes nothing for undefined", () => {
    expect(encoder.encode(undefined)).toEqual(new Uint8Array(0));
  });

  test("converts a non-string input to a string first", () => {
    expect(Array.from(encoder.encode(12 as unknown as string))).toEqual([0x31, 0x32]);
  });
});

describe("CrTextEncoder.encodeInto", () => {
  test.each(SAMPLES.map((text): [string] => [text]))("writes %p like the native encoder at every destination size", (text) => {
    for (const size of DESTINATION_SIZES) {
      const ours = new Uint8Array(size);
      const theirs = new Uint8Array(size);
      expect(encoder.encodeInto(text, ours)).toEqual(new TextEncoder().encodeInto(text, theirs));
      expect(Array.from(ours)).toEqual(Array.from(theirs));
    }
  });

  test("writes into a subarray at its offset", () => {
    const buffer = new Uint8Array(10);
    expect(encoder.encodeInto("ab€", buffer.subarray(2, 7))).toEqual({read: 3, written: 5});
    expect(Array.from(buffer)).toEqual([0, 0, 0x61, 0x62, 0xe2, 0x82, 0xac, 0, 0, 0]);
  });

  test.each(["abc", "aé", "a€", "a😀", "😀a", "\ud800a", ""])("stops %p before a character that does not fit", (text) => {
    for (let size = 0; size <= 6; size++) {
      const destination = new Uint8Array(size);
      const result = encoder.encodeInto(text, destination);
      expect(result).toEqual(wholeCharactersThatFit(text, size));
      expect(Array.from(destination.subarray(0, result.written))).toEqual(Array.from(utf8Encode(text).subarray(0, result.written)));
      expect(destination.subarray(result.written).every((byte) => byte === 0)).toBe(true);
    }
  });

  test("writes nothing of a surrogate pair that does not fit, like Node", () => {
    expect(encoder.encodeInto("😀a", new Uint8Array(3))).toEqual({read: 0, written: 0});
  });

  test.each([
    ["undefined", undefined],
    ["null", null],
    ["an array", [0, 0]],
    ["a Uint16Array", new Uint16Array(2)],
    ["a Uint8ClampedArray", new Uint8ClampedArray(2)],
    ["an ArrayBuffer", new ArrayBuffer(2)],
    ["a DataView", new DataView(new ArrayBuffer(2))],
  ] as [string, unknown][])("rejects %s as the destination", (_, destination) => {
    const error = thrown(() => encoder.encodeInto("a", destination as Uint8Array));
    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toBe("Failed to execute 'encodeInto' on 'TextEncoder': parameter 2 is not of type 'Uint8Array'.");
  });

  test("accepts a Uint8Array subclass", () => {
    class Bytes extends Uint8Array {}
    expect(encoder.encodeInto("ab", new Bytes(4))).toEqual({read: 2, written: 2});
  });
});

describe("encoding classes", () => {
  test("the encoder reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrTextEncoder())).toBe("[object TextEncoder]");
  });

  test("the decoder reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrTextDecoder())).toBe("[object TextDecoder]");
  });
});

describe("installEncoding", () => {
  test("fills missing globals", () => {
    const globals: Record<string, unknown> = {};
    installEncoding(globals);
    expect(globals.TextEncoder).toBe(CrTextEncoder);
    expect(globals.TextDecoder).toBe(CrTextDecoder);
  });

  test("keeps existing globals", () => {
    const globals: Record<string, unknown> = {TextEncoder, TextDecoder};
    installEncoding(globals);
    expect(globals.TextEncoder).toBe(TextEncoder);
    expect(globals.TextDecoder).toBe(TextDecoder);
  });

  test("names the installed classes like the browser's", () => {
    installEncoding({});
    expect([CrTextEncoder.name, CrTextDecoder.name]).toEqual([TextEncoder.name, TextDecoder.name]);
  });
});
