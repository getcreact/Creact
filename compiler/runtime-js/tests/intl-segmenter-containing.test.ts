import {describe, expect, test} from "bun:test";

import {CrSegmenter} from "../src/globals/intl/segmenter.js";

const INPUT = "e\u{301}x \u{1F468}\u{200D}\u{1F469}\u{200D}\u{1F467} end";
const FAMILY = "\u{1F468}\u{200D}\u{1F469}\u{200D}\u{1F467}";

describe("%Segments%.containing for graphemes", () => {
  const graphemes = new CrSegmenter("en").segment(INPUT);

  test.each([
    ["the first code unit", 0, {segment: "e\u{301}", index: 0, input: INPUT}],
    ["a code unit inside a cluster", 1, {segment: "e\u{301}", index: 0, input: INPUT}],
    ["a code unit inside a ZWJ sequence", 5, {segment: FAMILY, index: 4, input: INPUT}],
    ["the last code unit", INPUT.length - 1, {segment: "d", index: INPUT.length - 1, input: INPUT}],
  ])("finds the cluster around %s", (_position, index, expected) => {
    expect(graphemes.containing(index)).toEqual(expected);
  });

  test.each([-1, INPUT.length, Number.POSITIVE_INFINITY, Number.NEGATIVE_INFINITY])("is undefined for out of range index %p", (index) => {
    expect(graphemes.containing(index)).toBeUndefined();
  });

  test("a missing index means 0", () => {
    expect(graphemes.containing()).toEqual({segment: "e\u{301}", index: 0, input: INPUT});
  });

  test.each([
    [Number.NaN, 0],
    ["4", 4],
    [2.9, 2],
    [-0.5, 0],
  ])("index %p is converted to the integer %p", (index, start) => {
    expect(graphemes.containing(index)?.index).toBe(start);
  });

  test.each([Symbol("x"), 1n])("index %p is a TypeError", (index) => {
    expect(() => graphemes.containing(index)).toThrow(TypeError);
  });
});

describe("%Segments%.containing for words and sentences", () => {
  test("word data carries isWordLike in any order of calls", () => {
    const input = "Hi, it's me.";
    const words = new CrSegmenter("en", {granularity: "word"}).segment(input);

    expect([words.containing(10), words.containing(2), words.containing(6)]).toEqual([
      {segment: "me", index: 9, input, isWordLike: true},
      {segment: ",", index: 2, input, isWordLike: false},
      {segment: "it's", index: 4, input, isWordLike: true},
    ]);
  });

  test.each([
    [7, {segment: "Two? ", index: 5}],
    [14, {segment: "Three", index: 10}],
  ])("finds the sentence around index %p", (index, expected) => {
    const input = "One. Two? Three";
    const sentences = new CrSegmenter("en", {granularity: "sentence"}).segment(input);

    expect(sentences.containing(index)).toEqual({...expected, input});
  });
});
