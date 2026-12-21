import {describe, expect, test} from "bun:test";

import {CrSegmenter} from "../src/globals/intl/segmenter.js";

describe("%SegmentIterator%", () => {
  test("is its own iterable", () => {
    const iterator = new CrSegmenter("en").segment("ab")[Symbol.iterator]();

    expect((iterator as unknown as Iterable<unknown>)[Symbol.iterator]()).toBe(iterator);
  });

  test("reports the Segmenter String Iterator tag", () => {
    const iterator = new CrSegmenter("en").segment("ab")[Symbol.iterator]();

    expect(Object.prototype.toString.call(iterator)).toBe("[object Segmenter String Iterator]");
  });

  test("yields each segment and then stays done", () => {
    const iterator = new CrSegmenter("en").segment("ab")[Symbol.iterator]();

    expect([iterator.next(), iterator.next(), iterator.next(), iterator.next()]).toEqual([
      {value: {segment: "a", index: 0, input: "ab"}, done: false},
      {value: {segment: "b", index: 1, input: "ab"}, done: false},
      {value: undefined, done: true},
      {value: undefined, done: true},
    ]);
  });

  test("segments can be iterated more than once", () => {
    const segments = new CrSegmenter("en").segment("ab");

    expect([[...segments].length, [...segments].length]).toEqual([2, 2]);
  });

  test("next rejects a foreign receiver", () => {
    const iterator = new CrSegmenter().segment("a")[Symbol.iterator]();

    expect(() => iterator.next.call({})).toThrow(TypeError);
  });
});

describe("Intl.Segmenter segment input", () => {
  const segmenter = new CrSegmenter();

  test("a number is converted to a string", () => {
    expect([...segmenter.segment(42)].map((data) => data.segment)).toEqual(["4", "2"]);
  });

  test("a missing input segments the string undefined", () => {
    expect([...segmenter.segment()].map((data) => data.segment).join("")).toBe("undefined");
  });

  test("null segments the string null", () => {
    expect([...segmenter.segment(null)].map((data) => data.segment).join("")).toBe("null");
  });

  test("a symbol is a TypeError", () => {
    expect(() => segmenter.segment(Symbol("x"))).toThrow(TypeError);
  });

  test("grapheme data has Node's own keys", () => {
    expect(Object.keys(segmenter.segment("a").containing(0) ?? {})).toEqual(["segment", "index", "input"]);
  });

  test("word data adds isWordLike to Node's keys", () => {
    expect(Object.keys(new CrSegmenter("en", {granularity: "word"}).segment("a").containing(0) ?? {})).toEqual(["segment", "index", "input", "isWordLike"]);
  });
});

describe("Intl.Segmenter options", () => {
  test("resolvedOptions defaults to grapheme granularity", () => {
    expect(new CrSegmenter("nl").resolvedOptions()).toEqual({locale: "nl", granularity: "grapheme"});
  });

  test.each(["word", "sentence"] as const)("resolvedOptions reports %s granularity", (granularity) => {
    expect(new CrSegmenter("en-US", {granularity}).resolvedOptions()).toEqual({locale: "en-US", granularity});
  });

  test("the lookup matcher is accepted", () => {
    expect(new CrSegmenter("en", {localeMatcher: "lookup"}).resolvedOptions().granularity).toBe("grapheme");
  });

  test.each([
    ["granularity", "line"],
    ["localeMatcher", "fuzzy"],
  ])("an unknown %s value is a RangeError", (name, value) => {
    expect(() => new CrSegmenter("en", {[name]: value})).toThrow(RangeError);
  });

  test.each([null, "word"])("options %p are a TypeError", (options) => {
    expect(() => new CrSegmenter("en", options)).toThrow(TypeError);
  });

  test("an invalid locale tag is a RangeError", () => {
    expect(() => new CrSegmenter("not a tag!")).toThrow(RangeError);
  });
});

describe("Intl.Segmenter object", () => {
  test("requires new", () => {
    expect(() => (CrSegmenter as unknown as () => void)()).toThrow(TypeError);
  });

  test("containing rejects a foreign receiver", () => {
    const segments = new CrSegmenter().segment("a");

    expect(() => segments.containing.call({}, 0)).toThrow(TypeError);
  });

  test.each(["segment", "resolvedOptions"] as const)("%s rejects a foreign receiver", (name) => {
    expect(() => (CrSegmenter.prototype[name] as (this: unknown, ...args: unknown[]) => unknown).call({}, "a")).toThrow(TypeError);
  });

  test("supportedLocalesOf drops unknown locales", () => {
    expect(CrSegmenter.supportedLocalesOf(["nl-NL", "xx-YY", "en"])).toEqual(["nl-NL", "en"]);
  });

  test("supportedLocalesOf accepts the lookup matcher", () => {
    expect(CrSegmenter.supportedLocalesOf("de-DE", {localeMatcher: "lookup"})).toEqual(["de-DE"]);
  });

  test("supportedLocalesOf rejects an unknown matcher", () => {
    expect(() => CrSegmenter.supportedLocalesOf("en", {localeMatcher: "x"})).toThrow(RangeError);
  });

  test("supportedLocalesOf rejects null options", () => {
    expect(() => CrSegmenter.supportedLocalesOf("en", null)).toThrow(TypeError);
  });

  test("reports its Intl class name", () => {
    expect(Object.prototype.toString.call(new CrSegmenter())).toBe("[object Intl.Segmenter]");
  });

  test("has the spec function lengths", () => {
    expect([CrSegmenter.length, CrSegmenter.prototype.segment.length, CrSegmenter.supportedLocalesOf.length]).toEqual([0, 1, 1]);
  });
});
