import {defineIntlTag, receiverSlots} from "./define.js";
import {checkLocaleMatcher, optionsObject, stringOption, supportedLocales} from "./options.js";
import {resolveLocale} from "./locale/resolve.js";
import {graphemeEnd} from "./segmentation/grapheme.js";
import {sentenceEnd} from "./segmentation/sentence.js";
import wordBoundary from "./segmentation/word.js";

export type CrSegmenterGranularity = "grapheme" | "word" | "sentence";

interface CrResolvedSegmenterOptions {
  readonly locale: string;
  readonly granularity: CrSegmenterGranularity;
}

export interface CrSegmentData {
  readonly segment: string;
  readonly index: number;
  readonly input: string;
  readonly isWordLike?: boolean;
}

interface SegmenterSlots {
  readonly locale: string;
  readonly granularity: CrSegmenterGranularity;
}

interface SegmentsSlots {
  readonly granularity: CrSegmenterGranularity;
  readonly input: string;
  readonly bounds: number[];
}

interface IteratorSlots {
  readonly granularity: CrSegmenterGranularity;
  readonly input: string;
  position: number;
}

const OWNER = "Intl.Segmenter";
const GRANULARITIES: readonly CrSegmenterGranularity[] = ["grapheme", "word", "sentence"];

const segmenterSlots = new WeakMap<object, SegmenterSlots>();
const segmentsSlots = new WeakMap<object, SegmentsSlots>();
const iteratorSlots = new WeakMap<object, IteratorSlots>();

function segmentEnd(granularity: CrSegmenterGranularity, input: string, start: number): number {
  if (granularity === "grapheme") return graphemeEnd(input, start);

  return granularity === "word" ? wordBoundary(input, start).end : sentenceEnd(input, start);
}

function segmentAt(granularity: CrSegmenterGranularity, input: string, start: number): CrSegmentData {
  if (granularity !== "word") return {segment: input.slice(start, segmentEnd(granularity, input, start)), index: start, input};

  const {end, wordLike} = wordBoundary(input, start);

  return {segment: input.slice(start, end), index: start, input, isWordLike: wordLike};
}

function toIntegerOrInfinity(value: unknown): number {
  const number = +(value as number);

  return Number.isNaN(number) ? 0 : Math.trunc(number);
}

function lastBound(bounds: readonly number[]): number {
  return bounds[bounds.length - 1] ?? 0;
}

function extendBoundsPast(segments: SegmentsSlots, index: number): void {
  const {bounds, granularity, input} = segments;
  while (lastBound(bounds) <= index) bounds.push(segmentEnd(granularity, input, lastBound(bounds)));
}

function segmentStartAt(segments: SegmentsSlots, index: number): number {
  extendBoundsPast(segments, index);

  const bounds = segments.bounds;
  let low = 0;
  let high = bounds.length - 1;
  while (high - low > 1) {
    const middle = (low + high) >> 1;
    if (bounds[middle] <= index) low = middle;
    else high = middle;
  }

  return bounds[low];
}

class Segments {
  containing(index?: unknown): CrSegmentData | undefined {
    const segments = receiverSlots(segmentsSlots, this, "%Segments.prototype%.containing");
    const position = toIntegerOrInfinity(index);
    if (position < 0 || position >= segments.input.length) return undefined;

    return segmentAt(segments.granularity, segments.input, segmentStartAt(segments, position));
  }

  [Symbol.iterator](): SegmentIterator {
    const segments = receiverSlots(segmentsSlots, this, "%Segments.prototype%[@@iterator]");
    const iterator = new SegmentIterator();
    iteratorSlots.set(iterator, {granularity: segments.granularity, input: segments.input, position: 0});

    return iterator;
  }
}

class SegmentIterator {
  next(): IteratorResult<CrSegmentData, undefined> {
    const iterator = receiverSlots(iteratorSlots, this, "%SegmentIterator.prototype%.next");
    const start = iterator.position;
    if (start >= iterator.input.length) return {value: undefined, done: true};

    const segment = segmentAt(iterator.granularity, iterator.input, start);
    iterator.position = start + segment.segment.length;

    return {value: segment, done: false};
  }
}

Object.setPrototypeOf(SegmentIterator.prototype, Object.getPrototypeOf(Object.getPrototypeOf([][Symbol.iterator]())) as object);
defineIntlTag(SegmentIterator.prototype, "Segmenter String Iterator");

export class CrSegmenter {
  constructor(locales: unknown = undefined, options: unknown = undefined) {
    const resolved = resolveLocale(locales, []);
    const checked = optionsObject(options, OWNER);
    checkLocaleMatcher(checked, OWNER);
    const granularity = stringOption(checked, "granularity", GRANULARITIES, "grapheme", OWNER);

    segmenterSlots.set(this, {locale: resolved.locale, granularity});
  }

  segment(string?: unknown): Segments {
    const segmenter = receiverSlots(segmenterSlots, this, "Intl.Segmenter.prototype.segment");
    const segments = new Segments();
    segmentsSlots.set(segments, {
      granularity: segmenter.granularity,
      input: `${string as string}`,
      bounds: [0],
    });

    return segments;
  }

  resolvedOptions(): CrResolvedSegmenterOptions {
    const segmenter = receiverSlots(segmenterSlots, this, "Intl.Segmenter.prototype.resolvedOptions");

    return {locale: segmenter.locale, granularity: segmenter.granularity};
  }

  static supportedLocalesOf(locales: unknown, options: unknown = undefined): string[] {
    return supportedLocales(locales, options, `${OWNER}.supportedLocalesOf: options must not be null`, OWNER);
  }
}

defineIntlTag(CrSegmenter.prototype, "Intl.Segmenter");
