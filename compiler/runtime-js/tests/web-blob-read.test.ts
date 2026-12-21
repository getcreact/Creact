import {describe, expect, test} from "bun:test";

import {CrBlob, decodeText} from "../src/globals/blob.js";
import installBlob from "../src/globals/blob/install.js";

type NativeSlice = {slice(start?: number, end?: number): {text(): Promise<string>}};

const SLICE_RANGES: [number | undefined, number | undefined][] = [
  [undefined, undefined],
  [2, undefined],
  [2, 5],
  [-3, undefined],
  [-3, -1],
  [5, 2],
  [-100, 3],
  [3, 100],
  [100, undefined],
  [0, -100],
  [1.7, 4.2],
];

async function streamedText(stream: ReadableStream<Uint8Array>): Promise<string> {
  const reader = stream.getReader();
  const bytes: number[] = [];

  for (;;) {
    const {done, value} = await reader.read();
    if (done) break;

    bytes.push(...value);
  }

  return new TextDecoder().decode(new Uint8Array(bytes));
}

describe("CrBlob readers", () => {
  test("text() strips a UTF-8 BOM and replaces bad bytes", async () => {
    expect(await new CrBlob([new Uint8Array([0xef, 0xbb, 0xbf, 0x68, 0xff])]).text()).toBe("h\ufffd");
  });

  test("bytes() returns a fresh copy", async () => {
    const blob = new CrBlob(["ab"]);
    const bytes = await blob.bytes();
    bytes[0] = 0;
    expect(await blob.text()).toBe("ab");
  });

  test("arrayBuffer() returns an ArrayBuffer with the bytes", async () => {
    const buffer = await new CrBlob(["ab"]).arrayBuffer();
    expect(buffer).toBeInstanceOf(ArrayBuffer);
    expect(Array.from(new Uint8Array(buffer))).toEqual([0x61, 0x62]);
  });

  test("stream() yields the bytes once ReadableStream is installed", async () => {
    installBlob({});
    const blob = new CrBlob(["stream me"]) as CrBlob & {stream(): ReadableStream<Uint8Array>};
    expect(await streamedText(blob.stream())).toBe("stream me");
  });
});

describe("CrBlob.slice", () => {
  const digits = new CrBlob(["0123456789"]);
  const nativeDigits = new Blob(["0123456789"]) as unknown as NativeSlice;

  test.each(SLICE_RANGES)("slice(%p, %p) matches native", async (start, end) => {
    expect(await digits.slice(start, end).text()).toBe(await nativeDigits.slice(start, end).text());
  });

  test("a NaN start counts as 0", () => {
    expect(digits.slice(Number.NaN).size).toBe(10);
  });

  test("a NaN end counts as 0", () => {
    expect(digits.slice(2, Number.NaN).size).toBe(0);
  });

  test("infinite indices clamp to the ends", async () => {
    expect(await digits.slice(Number.NEGATIVE_INFINITY, Number.POSITIVE_INFINITY).text()).toBe("0123456789");
  });

  test("an end before the start gives an empty blob", () => {
    expect(digits.slice(3, 1).size).toBe(0);
  });

  test("the slice has no type by default", () => {
    expect(new CrBlob(["x"], {type: "text/plain"}).slice().type).toBe("");
  });

  test("the content type is lower-cased", () => {
    expect(digits.slice(0, 1, "Image/PNG").type).toBe("image/png");
  });

  test("an invalid content type is dropped", () => {
    expect(digits.slice(0, 1, "bad\u0001").type).toBe("");
  });
});

describe("decodeText", () => {
  test.each([
    ["a leading BOM", [0xef, 0xbb, 0xbf, 0x68, 0x69], "hi"],
    ["no BOM", [0x68, 0x69], "hi"],
    ["a second BOM", [0xef, 0xbb, 0xbf, 0xef, 0xbb, 0xbf], "\ufeff"],
    ["no bytes", [], ""],
  ] as [string, number[], string][])("drops only the first BOM with %s", (_, bytes, text) => {
    expect(decodeText(new Uint8Array(bytes))).toBe(text);
  });
});
