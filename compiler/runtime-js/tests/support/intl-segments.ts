import {CrSegmenter, type CrSegmentData, type CrSegmenterGranularity} from "../../src/globals/intl/segmenter.js";

export function segmentsOf(granularity: CrSegmenterGranularity, input: string): CrSegmentData[] {
  return [...new CrSegmenter("en", {granularity}).segment(input)];
}

export function segmentTextsOf(granularity: CrSegmenterGranularity, input: string): string[] {
  return segmentsOf(granularity, input).map((data) => data.segment);
}

export function markedWordsOf(input: string): string[] {
  return segmentsOf("word", input).map((data) => (data.isWordLike ? "+" : "") + data.segment);
}

export function expectedSegments(granularity: CrSegmenterGranularity, input: string, list: readonly string[]): CrSegmentData[] {
  let index = 0;

  return list.map((entry) => {
    const wordLike = entry.startsWith("+");
    const segment = wordLike ? entry.slice(1) : entry;
    const data: CrSegmentData = granularity === "word" ? {segment, index, input, isWordLike: wordLike} : {segment, index, input};
    index += segment.length;

    return data;
  });
}
