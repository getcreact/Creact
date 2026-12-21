import {describe, expect, test} from "bun:test";

import {NODE_CLUSTERED_GRAPHEMES, SAMPLES} from "./fixtures/intl-segmenter-node.js";
import {expectedSegments, segmentsOf, segmentTextsOf} from "./support/intl-segments.js";

const CLUSTERED_SAMPLES = Object.entries(NODE_CLUSTERED_GRAPHEMES).map(([name, graphemes]) => [name, SAMPLES[name] ?? "", graphemes] as const);
const PLAIN_SAMPLES = Object.entries(SAMPLES).filter(([name]) => !(name in NODE_CLUSTERED_GRAPHEMES));

describe("grapheme segmentation matches Node 24 / ICU 77", () => {
  test.each(PLAIN_SAMPLES)("%s splits into one grapheme per code point", (_name, input) => {
    expect(segmentsOf("grapheme", input)).toEqual(expectedSegments("grapheme", input, Array.from(input)));
  });

  test.each(CLUSTERED_SAMPLES)("%s keeps its clusters together", (_name, input, graphemes) => {
    expect(segmentsOf("grapheme", input)).toEqual(expectedSegments("grapheme", input, graphemes));
  });

  test("an empty string has no graphemes", () => {
    expect(segmentsOf("grapheme", "")).toEqual([]);
  });
});

describe("grapheme cluster edge cases split like ICU", () => {
  test.each([
    ["a prepended mark joins the next character", "\u{600}1a", ["\u{600}1", "a"]],
    ["a soft hyphen is its own grapheme", "a\u{AD}\u{301}", ["a", "\u{AD}", "\u{301}"]],
    ["a virama with a joiner forms one conjunct", "\u{915}\u{94D}\u{200D}\u{937}", ["\u{915}\u{94D}\u{200D}\u{937}"]],
    ["a virama with a non-joiner breaks the conjunct", "\u{915}\u{94D}\u{200C}\u{937}", ["\u{915}\u{94D}\u{200C}", "\u{937}"]],
    ["a joiner after a letter does not join a pictograph", "a\u{200D}\u{1F600}", ["a\u{200D}", "\u{1F600}"]],
    ["Hangul syllables with trailing jamo stay apart", "\u{AC00}\u{11A8}\u{AC01}\u{11A8}", ["\u{AC00}\u{11A8}", "\u{AC01}\u{11A8}"]],
    ["a spacing mark stays with its own base only", "\u{915}\u{93E}\u{1000}\u{102B}", ["\u{915}\u{93E}", "\u{1000}", "\u{102B}"]],
    ["a lone surrogate takes its combining mark", "a\u{D800}\u{301}b", ["a", "\u{D800}\u{301}", "b"]],
  ])("%s", (_behaviour, input, graphemes) => {
    expect(segmentTextsOf("grapheme", input)).toEqual(graphemes);
  });

  test("Thai graphemes match ICU", () => {
    expect(segmentTextsOf("grapheme", "สว\u{E31}สด\u{E35}คร\u{E31}บ ภาษาไทย")).toEqual(["ส", "ว\u{E31}", "ส", "ด\u{E35}", "ค", "ร\u{E31}", "บ", " ", "ภ", "า", "ษ", "า", "ไ", "ท", "ย"]);
  });
});
