import {describe, expect, test} from "bun:test";

import {NODE_SENTENCES, SAMPLES} from "./fixtures/intl-segmenter-node.js";
import {expectedSegments, segmentsOf, segmentTextsOf} from "./support/intl-segments.js";

const SENTENCE_SAMPLES = Object.entries(NODE_SENTENCES).map(([name, sentences]) => [name, SAMPLES[name] ?? "", sentences] as const);

describe("sentence segmentation matches Node 24 / ICU 77", () => {
  test.each(SENTENCE_SAMPLES)("%s splits into Node's sentences", (_name, input, sentences) => {
    expect(segmentsOf("sentence", input)).toEqual(expectedSegments("sentence", input, sentences));
  });

  test("lowercase after a full stop continues the sentence", () => {
    expect(segmentTextsOf("sentence", "See p. 5 of vol. iii. Then stop.")).toEqual(["See p. 5 of vol. iii. ", "Then stop."]);
  });

  test("a paragraph separator ends a sentence but a stop inside brackets does not", () => {
    expect(segmentTextsOf("sentence", "He left.\u{2029}Gone (really.) ok")).toEqual(["He left.\u{2029}", "Gone (really.) ok"]);
  });

  test("Japanese splits at the ideographic full stop", () => {
    expect(segmentTextsOf("sentence", "日本語のテキストです。東京タワーへ行きます。")).toEqual(["日本語のテキストです。", "東京タワーへ行きます。"]);
  });
});
