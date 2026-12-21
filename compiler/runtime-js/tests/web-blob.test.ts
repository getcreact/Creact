import {describe, expect, test} from "bun:test";

import {blobBytes, CrBlob} from "../src/globals/blob.js";
import {CrFile} from "../src/globals/blob/file.js";
import installBlob from "../src/globals/blob/install.js";

function bytesOf(blob: CrBlob): number[] {
  return Array.from(blobBytes(blob));
}

describe("CrBlob parts", () => {
  test("an empty blob has no size, type or bytes", () => {
    const blob = new CrBlob();
    expect([blob.size, blob.type, bytesOf(blob)]).toEqual([0, "", []]);
  });

  test("an empty sequence gives an empty blob", () => {
    expect(new CrBlob([]).size).toBe(0);
  });

  test("string, buffer, view and blob parts concatenate as bytes", () => {
    const blob = new CrBlob([
      "a",
      new Uint8Array([1, 2, 3]).buffer,
      new Uint8Array([9, 4, 5, 9]).subarray(1, 3),
      new DataView(new Uint8Array([6, 7]).buffer),
      new CrBlob(["€"]),
      new Uint16Array([0x0201]),
    ]);
    expect(bytesOf(blob)).toEqual([0x61, 1, 2, 3, 4, 5, 6, 7, 0xe2, 0x82, 0xac, 1, 2]);
    expect(blob.size).toBe(13);
  });

  test("matches the native Blob byte for byte", async () => {
    const parts = ["héllo", new Uint8Array([0, 255]), "😀"];
    expect(bytesOf(new CrBlob(parts))).toEqual(Array.from(new Uint8Array(await new Blob(parts).arrayBuffer())));
  });

  test("non-string parts become strings and lone surrogates become U+FFFD", async () => {
    const blob = new CrBlob([42 as unknown as string, {} as unknown as string, "\ud800"]);
    expect(await blob.text()).toBe("42[object Object]\ufffd");
  });

  test("a view part contributes only its own window", () => {
    const window = new Uint8Array([9, 1, 2, 9]).subarray(1, 3);
    expect(bytesOf(new CrBlob([window]))).toEqual([1, 2]);
    expect(bytesOf(new CrBlob([window, window]))).toEqual([1, 2, 1, 2]);
  });

  test("a blob part contributes its bytes, also when repeated", () => {
    const inner = new CrBlob(["ab", new Uint8Array([1])]);
    expect(bytesOf(new CrBlob([inner]))).toEqual([0x61, 0x62, 1]);
    expect(bytesOf(new CrBlob([inner, inner]))).toEqual([0x61, 0x62, 1, 0x61, 0x62, 1]);
  });

  test("any iterable is accepted as the parts", () => {
    expect(new CrBlob(new Set(["a", "b"])).size).toBe(2);
  });

  test.each(["abc", 5, null])("parts of %p are rejected because they are not a sequence", (parts) => {
    expect(() => new CrBlob(parts as never)).toThrow(TypeError);
  });
});

describe("CrBlob copies its parts", () => {
  test.each([
    ["a typed array", () => new Uint8Array([1, 2]), (part: Uint8Array) => part.fill(99)],
    ["an ArrayBuffer", () => new Uint8Array([1, 2]).buffer, (part: ArrayBuffer) => new Uint8Array(part).fill(99)],
    ["a DataView", () => new DataView(new Uint8Array([1, 2]).buffer), (part: DataView) => part.setUint8(0, 99)],
  ] as [string, () => ArrayBuffer | ArrayBufferView, (part: ArrayBuffer | ArrayBufferView) => void][])("a lone %s part", (_, makePart, overwrite) => {
    const part = makePart();
    const blob = new CrBlob([part]);
    overwrite(part);
    expect(bytesOf(blob)).toEqual([1, 2]);
  });

  test("several buffer parts", () => {
    const bytes = new Uint8Array([1, 2]);
    const words = new Uint16Array([0x0403]);
    const blob = new CrBlob([bytes, "x", words]);
    bytes[0] = 99;
    words[0] = 0;
    expect(bytesOf(blob)).toEqual([1, 2, 0x78, 3, 4]);
  });
});

describe("CrBlob options", () => {
  test("lower-cases the type", () => {
    expect(new CrBlob([], {type: "Text/HTML; Charset=UTF-8"}).type).toBe("text/html; charset=utf-8");
  });

  test.each(["text/plainé", "a\nb"])("drops the invalid type %p", (type) => {
    expect(new CrBlob([], {type}).type).toBe("");
  });

  test("accepts native endings without changing the bytes", () => {
    expect(bytesOf(new CrBlob(["a\nb"], {endings: "native"}))).toEqual([0x61, 0x0a, 0x62]);
  });

  test("rejects unknown endings", () => {
    expect(() => new CrBlob([], {endings: "weird" as never})).toThrow(TypeError);
  });
});

describe("CrBlob identity", () => {
  test("reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrBlob())).toBe("[object Blob]");
  });

  test("a file is a blob", () => {
    expect(new CrFile([], "f")).toBeInstanceOf(CrBlob);
  });
});

describe("installBlob", () => {
  test("fills missing globals", () => {
    const globals: Record<string, unknown> = {};
    installBlob(globals);
    expect(globals.Blob).toBe(CrBlob);
    expect(globals.File).toBe(CrFile);
  });

  test("keeps existing globals", () => {
    const globals: Record<string, unknown> = {Blob, File};
    installBlob(globals);
    expect(globals.Blob).toBe(Blob);
    expect(globals.File).toBe(File);
  });
});
