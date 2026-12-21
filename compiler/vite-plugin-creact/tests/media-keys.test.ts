import {describe, expect, test} from "bun:test";

import {diagnosticsOf} from "./support/declaration-diagnostics";
import {extract} from "./support/extract";
import {BLACK_RULE, mediaKeys, queryKeys} from "./support/media-keys";

const UNSUPPORTED_QUERY =
  "dropped: @media has an unsupported query that never matches (only width/height in px, rem or em, aspect-ratio, orientation, resolution, hover, any-hover, pointer, any-pointer and the prefers-*/forced-colors preferences) [unsupported-rule]";

describe("size feature keys", () => {
  test("min/max width and height serialize with a space after the colon", () => {
    expect(
      mediaKeys(`
        @media (min-width: 640px) { .a { color: #000000; } }
        @media (max-width: 480px) { .b { color: #000000; } }
        @media (min-height: 400px) { .c { color: #000000; } }
        @media (max-height: 300px) { .d { color: #000000; } }
      `),
    ).toEqual(["(min-width: 640px)", "(max-width: 480px)", "(min-height: 400px)", "(max-height: 300px)"]);
  });

  test.each([
    ["(min-width: 100px) and (max-width: 200px)", "(max-width: 200px) and (min-width: 100px)"],
    ["(min-height: 10px) and (min-width: 30px) and (max-height: 20px)", "(max-height: 20px) and (min-height: 10px) and (min-width: 30px)"],
  ])("%s joins its features sorted by dimension then prefix", (query, key) => {
    expect(queryKeys(query)).toEqual([key]);
  });

  test.each([
    ["(width >= 700px)", "(min-width: 700px)"],
    ["(width <= 900px)", "(max-width: 900px)"],
    ["(height > 5px)", "(min-height: 5.02px)"],
    ["(height < 5px)", "(max-height: 4.98px)"],
    ["(600px <= width)", "(min-width: 600px)"],
    ["(width > 30em)", "(min-width: 480.02px)"],
  ])("the range %s becomes %s", (query, key) => {
    expect(queryKeys(query)).toEqual([key]);
  });

  test.each([
    ["(600px <= width <= 2000px)", "(max-width: 2000px) and (min-width: 600px)"],
    ["(2000px > width >= 600px)", "(max-width: 1999.98px) and (min-width: 600px)"],
    ["(400px < height < 900px)", "(max-height: 899.98px) and (min-height: 400.02px)"],
    ["(400px <= width < 900px)", "(max-width: 899.98px) and (min-width: 400px)"],
  ])("the double-bounded range %s keeps both bounds", (query, key) => {
    expect(queryKeys(query)).toEqual([key]);
  });

  test.each([
    ["(width: 600px)", "(max-width: 600px) and (min-width: 600px)"],
    ["(height: 300px)", "(max-height: 300px) and (min-height: 300px)"],
    ["(width = 600px)", "(max-width: 600px) and (min-width: 600px)"],
  ])("%s matches that exact size", (query, key) => {
    expect(queryKeys(query)).toEqual([key]);
  });

  test("a unitless number is read as px", () => {
    expect(queryKeys("(min-width: 0)")).toEqual(["(min-width: 0px)"]);
  });

  test("em and rem breakpoints use the initial 16px font size, whatever rootFontSizePx is", () => {
    const {mq} = extract(`@media (min-width: 20em) and (max-width: 40rem) { .a { width: 1rem; } }`, {rootFontSizePx: 10});

    expect(mq).toEqual({"(max-width: 640px) and (min-width: 320px)": {a: {width: 10}}});
  });
});

describe("media types", () => {
  test.each(["screen", "only screen", "all"])("%s keeps the query", (mediaType) => {
    expect(queryKeys(`${mediaType} and (min-width: 1024px)`)).toEqual(["(min-width: 1024px)"]);
  });

  test("another media type never applies", () => {
    expect(queryKeys("print and (min-width: 1024px)")).toEqual([]);
  });

  test("not all never applies", () => {
    const never = extract(`@media not all ${BLACK_RULE}`);

    expect(never.mq).toEqual({});
    expect(never.styles.a).toBeUndefined();
  });

  test("not print always applies", () => {
    const always = extract(`@media not print ${BLACK_RULE}`);

    expect(always.mq).toEqual({});
    expect(always.styles.a).toEqual({color: "#000000"});
  });
});

describe("negated and listed queries", () => {
  test.each([
    ["not all and (min-width: 5px)", ["(max-width: 4.98px)"]],
    ["not (width: 600px)", ["(min-width: 600.02px)", "(max-width: 599.98px)"]],
  ])("%s leaves the sizes outside it", (query, keys) => {
    expect(queryKeys(query)).toEqual(keys);
  });

  test("a comma list keeps each query", () => {
    expect(queryKeys("(min-width: 5px), (min-height: 5px)")).toEqual(["(min-width: 5px)", "(min-height: 5px)"]);
  });
});

describe("queries the runtime cannot evaluate", () => {
  test.each(["(scan: interlace)", "(pointer: thumb)", "(aspect-ratio: 1/0)", "(width: 10vw)", "(width)"])("%s drops the block with one warning", (query) => {
    const dropped = extract(`@media ${query} ${BLACK_RULE}`);

    expect(dropped.mq).toEqual({});
    expect(dropped.styles.a).toBeUndefined();
    expect(diagnosticsOf(dropped.warnings)).toEqual([UNSUPPORTED_QUERY]);
  });

  test.each(["(width: 2dppx)", "(400px <= hover <= 900px)", "(hover >= none)", "(400px = width = 500px)"])("%s is rejected by the parser and drops the block", (query) => {
    const dropped = extract(`@media ${query} ${BLACK_RULE}`);

    expect(dropped.mq).toEqual({});
    expect(dropped.styles.a).toBeUndefined();
    expect(diagnosticsOf(dropped.warnings)).toEqual(["dropped: invalid CSS skipped by the parser: Invalid media query [unsupported-rule]", UNSUPPORTED_QUERY]);
  });
});
