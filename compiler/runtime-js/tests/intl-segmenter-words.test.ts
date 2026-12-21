import {describe, expect, test} from "bun:test";

import {CrSegmenter} from "../src/globals/intl/segmenter.js";
import {NODE_WORDS, SAMPLES} from "./fixtures/intl-segmenter-node.js";
import {expectedSegments, markedWordsOf, segmentsOf} from "./support/intl-segments.js";

const WORD_SAMPLES = Object.entries(NODE_WORDS).map(([name, words]) => [name, SAMPLES[name] ?? "", words] as const);

describe("word segmentation matches Node 24 / ICU 77", () => {
  test.each(WORD_SAMPLES)("%s splits into Node's words", (_name, input, words) => {
    expect(segmentsOf("word", input)).toEqual(expectedSegments("word", input, words));
  });

  test("an empty string has no words", () => {
    expect(segmentsOf("word", "")).toEqual([]);
  });

  test("an emoji joined by ZWJ to a letter-like pictograph is word-like", () => {
    expect(markedWordsOf("\u{1F600}\u{200D}\u{2139}")).toEqual(["+\u{1F600}\u{200D}\u{2139}"]);
  });
});

describe("word segmentation without CJK and Thai dictionaries", () => {
  test("Japanese breaks at script changes", () => {
    expect(markedWordsOf("日本語のテキストです。東京タワーへ行きます。")).toEqual(["+日本語", "+の", "+テキスト", "+です", "。", "+東京", "+タワー", "+へ", "+行", "+きます", "。"]);
  });

  test("a Thai run stays one word", () => {
    expect(markedWordsOf("สว\u{E31}สด\u{E35}คร\u{E31}บ ภาษาไทย")).toEqual(["+สว\u{E31}สด\u{E35}คร\u{E31}บ", " ", "+ภาษาไทย"]);
  });
});

describe("isWordLike after a trailing connector", () => {
  function firstWordLike(input: string): boolean | undefined {
    return new CrSegmenter("en", {granularity: "word"}).segment(input).containing(0)?.isWordLike;
  }

  test.each(["a_", "__", "\u{5D0}'"])("%p, ending in a bare connector, is word-like", (input) => {
    expect(firstWordLike(input)).toBe(true);
  });

  test.each(["a_\u{301}", "1_\u{200D}", "\u{5D0}'\u{301}"])("%p, ending in a connector with a mark, is not word-like, as in ICU", (input) => {
    expect(firstWordLike(input)).toBe(false);
  });

  test.each(["a_b\u{301}", "_a\u{301}"])("%p, with a mark after a letter, stays word-like", (input) => {
    expect(firstWordLike(input)).toBe(true);
  });
});
