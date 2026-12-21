import {describe, expect, test} from "bun:test";

import {utf8Decode} from "../src/globals/encoding/decoders.js";
import {CrTextDecoder} from "../src/globals/encoding/text-codecs.js";

const BOUNDARY_BYTES = [0x00, 0x41, 0x7f, 0x80, 0x8f, 0x90, 0x9f, 0xa0, 0xbf, 0xc0, 0xc1, 0xc2, 0xdf, 0xe0, 0xe1, 0xec, 0xed, 0xee, 0xef, 0xf0, 0xf1, 0xf3, 0xf4, 0xf5, 0xff];

function pseudoRandom(seed: number): () => number {
  let state = seed;

  return () => {
    state = (state * 1103515245 + 12345) & 0x7fffffff;

    return state >> 8;
  };
}

function boundaryBytes(next: () => number, length: number): Uint8Array {
  return new Uint8Array(length).map(() => BOUNDARY_BYTES[next() % BOUNDARY_BYTES.length] ?? 0);
}

function throws(decode: () => unknown): boolean {
  try {
    decode();

    return false;
  } catch {
    return true;
  }
}

function boundarySequences(prefix: readonly number[], length: number): number[][] {
  if (length === 0) return [[...prefix]];

  return BOUNDARY_BYTES.flatMap((byte) => boundarySequences([...prefix, byte], length - 1));
}

function mismatchesWithNative(inputs: readonly number[][]): number[][] {
  const native = new TextDecoder();

  return inputs.filter((input) => utf8Decode(new Uint8Array(input)) !== native.decode(new Uint8Array(input)));
}

describe("utf8Decode matches the native decoder", () => {
  test.each([1, 2, 3])("for every %p byte combination of boundary bytes", (length) => {
    expect(mismatchesWithNative(boundarySequences([], length))).toEqual([]);
  });

  test.each([0xf0, 0xf1, 0xf4])("for every 4 byte combination after the lead byte %p", (lead) => {
    expect(mismatchesWithNative(boundarySequences([lead], 3))).toEqual([]);
  });

  test("for random malformed input", () => {
    const next = pseudoRandom(212);
    const native = new TextDecoder("utf-8", {ignoreBOM: true});

    for (let round = 0; round < 400; round++) {
      const input = boundaryBytes(next, 1 + (next() % 12));
      expect(utf8Decode(input)).toBe(native.decode(input));
    }
  });
});

describe("CrTextDecoder matches the native decoder", () => {
  test("for random malformed input streamed in two chunks", () => {
    const next = pseudoRandom(212);
    const native = new TextDecoder("utf-8", {ignoreBOM: true});

    for (let round = 0; round < 400; round++) {
      const input = boundaryBytes(next, 1 + (next() % 12));
      const split = next() % (input.length + 1);
      const decoder = new CrTextDecoder("utf-8", {ignoreBOM: true});
      const streamed = decoder.decode(input.subarray(0, split), {stream: true}) + decoder.decode(input.subarray(split));
      expect(streamed).toBe(native.decode(input));
    }
  });

  test("fatal mode rejects exactly the input the native fatal decoder rejects", () => {
    const next = pseudoRandom(7);

    for (let round = 0; round < 400; round++) {
      const input = boundaryBytes(next, 1 + (next() % 5));
      const ours = throws(() => new CrTextDecoder("utf-8", {fatal: true}).decode(input));
      const theirs = throws(() => new TextDecoder("utf-8", {fatal: true}).decode(input));
      expect(ours).toBe(theirs);
    }
  });
});
