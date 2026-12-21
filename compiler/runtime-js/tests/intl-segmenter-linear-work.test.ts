import {describe, expect, test} from "bun:test";

import {CrSegmenter, type CrSegmenterGranularity} from "../src/globals/intl/segmenter.js";

const PROSE = "The quick brown fox jumps over the lazy dog. It's 3.14, isn't it? ";

function countStringReads(run: () => void): number {
  const proto = String.prototype;
  const {charCodeAt, codePointAt} = proto;
  let reads = 0;
  proto.charCodeAt = function (this: string, index: number) {
    reads++;

    return charCodeAt.call(this, index);
  };
  proto.codePointAt = function (this: string, index: number) {
    reads++;

    return codePointAt.call(this, index);
  };
  try {
    run();
  } finally {
    proto.charCodeAt = charCodeAt;
    proto.codePointAt = codePointAt;
  }

  return reads;
}

function expectLinearReads(readsFor: (repeat: number) => number, repeat: number): void {
  expect(readsFor(repeat * 2)).toBeLessThanOrEqual(readsFor(repeat) * 2 + 16);
}

function countSegments(text: string, granularity: CrSegmenterGranularity = "grapheme"): number {
  let count = 0;
  for (const _ of new CrSegmenter("en", {granularity}).segment(text)) count++;

  return count;
}

function containingReadsNearTheEnd(repeat: number): number {
  const text = "a\u{301}".repeat(repeat);
  const segments = new CrSegmenter("en").segment(text);

  return countStringReads(() => segments.containing(text.length - 1));
}

describe("segmenter work grows linearly with the text", () => {
  test.each(["grapheme", "word", "sentence"] as const)("iterating %s segments reads each character a bounded number of times", (granularity) => {
    expectLinearReads((repeat) => countStringReads(() => countSegments(PROSE.repeat(repeat), granularity)), 750);
  });

  test("100k ASCII characters give one grapheme per character", () => {
    const text = PROSE.repeat(1500);

    expect(countSegments(text)).toBe(text.length);
  });

  test("100k ASCII characters give the expected word count", () => {
    expect(countSegments(PROSE.repeat(1500), "word")).toBe(1500 * 29);
  });

  test("containing finds the last cluster of a long text", () => {
    const text = "a\u{301}".repeat(50000);
    const segments = new CrSegmenter("en").segment(text);

    expect(segments.containing(text.length - 1)).toEqual({segment: "a\u{301}", index: text.length - 2, input: text});
  });

  test("containing near the start of a long text finds its cluster", () => {
    const segments = new CrSegmenter("en").segment("a\u{301}".repeat(50000));

    expect(segments.containing(3)?.index).toBe(2);
  });

  test("containing near the end reads a bounded number of characters per character", () => {
    expectLinearReads(containingReadsNearTheEnd, 25000);
  });
});
