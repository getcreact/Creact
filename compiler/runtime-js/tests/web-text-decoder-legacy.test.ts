import {describe, expect, test} from "bun:test";

import {CrTextDecoder} from "../src/globals/encoding/text-codecs.js";

type NativeLabel = ConstructorParameters<typeof TextDecoder>[0];

function bytes(...values: number[]): Uint8Array {
  return new Uint8Array(values);
}

const LE_WITH_BOM = bytes(0xff, 0xfe, 0x68, 0x00, 0x3d, 0xd8, 0x00, 0xde);
const BE_WITH_BOM = bytes(0xfe, 0xff, 0x00, 0x68, 0xd8, 0x3d, 0xde, 0x00);
const LE_LONE_HIGH_SURROGATE = bytes(0x00, 0xd8, 0x61, 0x00);

function nativeFatal(label: string): TextDecoder {
  return new TextDecoder(label as NativeLabel, {fatal: true});
}

describe("CrTextDecoder utf-16", () => {
  test("decodes utf-16le with a BOM and a surrogate pair", () => {
    expect(new CrTextDecoder("utf-16le").decode(LE_WITH_BOM)).toBe("h😀");
  });

  test("decodes utf-16le like the native decoder", () => {
    expect(new CrTextDecoder("utf-16le").decode(LE_WITH_BOM)).toBe(new TextDecoder("utf-16le").decode(LE_WITH_BOM));
  });

  test("decodes utf-16be with a BOM and a surrogate pair", () => {
    expect(new CrTextDecoder("utf-16be").decode(BE_WITH_BOM)).toBe("h😀");
  });

  test("replaces a lone surrogate like the native decoder", () => {
    expect(new CrTextDecoder("utf-16le").decode(LE_LONE_HIGH_SURROGATE)).toBe(new TextDecoder("utf-16le").decode(LE_LONE_HIGH_SURROGATE));
  });

  test("replaces an odd trailing byte with U+FFFD", () => {
    expect(new CrTextDecoder("utf-16le").decode(bytes(0x61))).toBe("\ufffd");
  });

  test("joins characters split across stream chunks", () => {
    const decoder = new CrTextDecoder("utf-16le");
    const input = bytes(0x68, 0x00, 0x3d, 0xd8, 0x00, 0xde);
    let out = "";

    for (let index = 0; index < input.length; index++) {
      out += decoder.decode(input.subarray(index, index + 1), {stream: true});
    }

    expect(out + decoder.decode()).toBe("h😀");
  });
});

describe("CrTextDecoder utf-16 fatal mode", () => {
  test("rejects a lone high surrogate", () => {
    expect(() => new CrTextDecoder("utf-16le", {fatal: true}).decode(LE_LONE_HIGH_SURROGATE)).toThrow(TypeError);
  });

  test.each(["utf-16le", "utf-16be"])("%s rejects a lone low surrogate like native", (label) => {
    expect(() => new CrTextDecoder(label, {fatal: true}).decode(bytes(0xdc, 0xdc))).toThrow(TypeError);
    expect(() => nativeFatal(label).decode(bytes(0xdc, 0xdc))).toThrow(TypeError);
  });

  test.each(["utf-16le", "utf-16be"])("%s rejects an odd trailing byte like native", (label) => {
    expect(() => new CrTextDecoder(label, {fatal: true}).decode(bytes(0x41))).toThrow(TypeError);
    expect(() => nativeFatal(label).decode(bytes(0x41))).toThrow(TypeError);
  });
});

describe("CrTextDecoder windows-1252", () => {
  const everyByte = new Uint8Array(256).map((_, index) => index);

  test("decodes every byte like the native decoder", () => {
    expect(new CrTextDecoder("windows-1252").decode(everyByte)).toBe(new TextDecoder("windows-1252").decode(everyByte));
  });

  test("maps 0x80 to the euro sign and passes latin1 through", () => {
    expect(new CrTextDecoder("latin1").decode(bytes(0x80, 0xe9))).toBe("€é");
  });

  test("never fails in fatal mode", () => {
    const text = new CrTextDecoder("windows-1252", {fatal: true}).decode(everyByte);
    expect(text).toBe(new TextDecoder("windows-1252", {fatal: true}).decode(everyByte));
    expect(text.length).toBe(256);
  });
});
