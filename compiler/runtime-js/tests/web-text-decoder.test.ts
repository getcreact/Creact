import {describe, expect, test} from "bun:test";

import {CrTextDecoder} from "../src/globals/encoding/text-codecs.js";
import {utf8Encode} from "../src/globals/encoding/utf8.js";
import {thrown} from "./support/thrown.js";

type NativeLabel = ConstructorParameters<typeof TextDecoder>[0];

const LABELS: [string, string][] = [
  ["utf-8", "utf-8"],
  ["UTF8", "utf-8"],
  [" unicode-1-1-utf-8\n", "utf-8"],
  [" UTF-8\n", "utf-8"],
  ["unicode11utf8", "utf-8"],
  ["x-unicode20utf8", "utf-8"],
  ["utf-16le", "utf-16le"],
  ["utf-16", "utf-16le"],
  ["UTF-16BE", "utf-16be"],
  ["latin1", "windows-1252"],
  ["Latin1", "windows-1252"],
  ["ascii", "windows-1252"],
  ["iso-8859-1", "windows-1252"],
];

const NOT_LABELS = ["klingon", "utf-7", "constructor", "toString", "valueOf", "__proto__", "hasOwnProperty"];

const HELLO = utf8Encode("héllo");

describe("CrTextDecoder labels", () => {
  test.each(LABELS)("%p resolves to %p like native", (label, encoding) => {
    expect(new CrTextDecoder(label).encoding as string).toBe(encoding);
    expect(new TextDecoder(label as NativeLabel).encoding).toBe(encoding);
  });

  test.each(NOT_LABELS)("%p is rejected with a RangeError like native", (label) => {
    expect(() => new CrTextDecoder(label)).toThrow(RangeError);
    expect(() => new TextDecoder(label as NativeLabel)).toThrow(RangeError);
  });

  test("defaults to utf-8", () => {
    expect(new CrTextDecoder().encoding).toBe("utf-8");
  });
});

describe("CrTextDecoder flags", () => {
  test("exposes fatal and ignoreBOM as given", () => {
    const decoder = new CrTextDecoder("utf-8", {fatal: true, ignoreBOM: true});
    expect([decoder.fatal, decoder.ignoreBOM]).toEqual([true, true]);
  });

  test("defaults fatal and ignoreBOM to false", () => {
    const decoder = new CrTextDecoder();
    expect([decoder.fatal, decoder.ignoreBOM]).toEqual([false, false]);
  });
});

describe("CrTextDecoder input", () => {
  test.each([
    ["a Uint8Array", HELLO],
    ["an ArrayBuffer", HELLO.buffer],
    ["a DataView", new DataView(HELLO.buffer)],
    ["a subarray", new Uint8Array([0x7a, ...HELLO, 0x7a]).subarray(1, HELLO.length + 1)],
  ] as [string, ArrayBuffer | ArrayBufferView][])("decodes %s", (_, input) => {
    expect(new CrTextDecoder().decode(input)).toBe("héllo");
  });

  test("decodes the bytes of a wider typed array", () => {
    expect(new CrTextDecoder().decode(new Uint16Array([0x6968]))).toBe("hi");
  });

  test("decodes a SharedArrayBuffer", () => {
    const shared = new SharedArrayBuffer(2);
    new Uint8Array(shared).set([0x68, 0x69]);
    expect(new CrTextDecoder().decode(shared)).toBe("hi");
  });

  test("decodes nothing when called without input", () => {
    expect(new CrTextDecoder().decode()).toBe("");
  });

  test.each([
    ["a string", "abc"],
    ["null", null],
    ["a plain array", [65]],
    ["a number", 65],
    ["a plain object", {}],
  ] as [string, unknown][])("rejects %s with a TypeError like native", (_, input) => {
    const error = thrown(() => new CrTextDecoder().decode(input));
    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toContain("not of type '(ArrayBuffer or ArrayBufferView)'");
    expect(() => new TextDecoder().decode(input as Uint8Array)).toThrow(TypeError);
  });
});

describe("CrTextDecoder BOM", () => {
  const withBom = new Uint8Array([0xef, 0xbb, 0xbf, 0x68, 0x69]);

  test("strips a leading BOM", () => {
    expect(new CrTextDecoder().decode(withBom)).toBe("hi");
  });

  test("keeps a leading BOM with ignoreBOM", () => {
    expect(new CrTextDecoder("utf-8", {ignoreBOM: true}).decode(withBom)).toBe("\ufeffhi");
  });

  test("keeps a BOM that is not at the start", () => {
    expect(new CrTextDecoder().decode(new Uint8Array([0x68, 0xef, 0xbb, 0xbf]))).toBe("h\ufeff");
  });

  test("strips the BOM again on every new non-stream decode", () => {
    const decoder = new CrTextDecoder();
    const bom = new Uint8Array([0xef, 0xbb, 0xbf, 0x61]);
    expect(decoder.decode(bom)).toBe("a");
    expect(decoder.decode(bom)).toBe("a");
  });
});
