import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

describe("cascade: media queries", () => {
  test("nested @media keeps the outer query", () => {
    const {mq} = extract(`@media (min-width: 100px) { @media (max-width: 200px) { .a { width: 1px; } } }`);

    expect(mq).toEqual({"(max-width: 200px) and (min-width: 100px)": {a: {width: 1}}});
  });

  test("nested @media whose ranges cannot overlap is dropped", () => {
    const {mq} = extract(`@media (min-width: 300px) { @media (max-width: 200px) { .a { width: 1px; } } }`);

    expect(mq).toEqual({});
  });

  test("rem and em breakpoints convert to px", () => {
    const {mq} = extract(`@media (min-width: 40rem) { .a { width: 1px; } } @media (max-width: 20em) { .b { width: 1px; } }`);

    expect(Object.keys(mq).sort()).toEqual(["(max-width: 320px)", "(min-width: 640px)"]);
  });

  test("a comma list applies to every listed query", () => {
    const {mq} = extract(`@media (max-width: 100px), (min-width: 900px) { .a { width: 1px; } }`);

    expect(mq).toEqual({"(max-width: 100px)": {a: {width: 1}}, "(min-width: 900px)": {a: {width: 1}}});
  });

  test("tables are ordered so later rules win when several queries match", () => {
    const {mq} = extract(`@media (min-width: 600px) { .a { width: 1px; } } @media (min-width: 1000px) { .a { width: 2px; } }`);

    expect(Object.keys(mq)).toEqual(["(min-width: 600px)", "(min-width: 1000px)"]);
  });

  test("an unconditional rule after a @media rule overrides it", () => {
    const {styles, mq} = extract(`@media (min-width: 600px) { .a { width: 1px; } } .a { width: 2px; }`);

    expect(styles.a).toEqual({width: 2});
    expect(mq["(min-width: 600px)"]?.a).not.toHaveProperty("width");
  });
});

describe("cascade: conditional group rules", () => {
  test.each(["(display: flex)", "(--a: 0)", "(width: var(--a))"])("@supports %s applies", (condition) => {
    const {styles} = extract(`@supports ${condition} { .a { width: 1px; } }`);

    expect(styles.a).toEqual({width: 1});
  });

  test.each(["not (display: flex)", "(filter: url(#f))"])("@supports %s does not apply", (condition) => {
    const {styles} = extract(`@supports ${condition} { .a { width: 1px; } }`);

    expect(styles).toEqual({});
  });

  test("@supports selector() evaluates against what creact can match", () => {
    const {styles} = extract(`
      @supports selector(:focus-visible) { .a { width: 1px; } }
      @supports selector(:has(> img)) { .b { width: 1px; } }
      @supports not selector(::before) { .c { width: 1px; } }
      @supports selector(:visited) { .d { width: 1px; } }
    `);

    expect(Object.keys(styles).sort()).toEqual(["a", "b", "c"]);
  });

  test("@container bodies are not applied", () => {
    const {styles} = extract(`@container (min-width: 1px) { .a { width: 1px; } }`);

    expect(styles).toEqual({});
  });

  test("@starting-style bodies are emitted under starting: keys", () => {
    const {styles} = extract(`.a { opacity: 1; } @starting-style { .a { opacity: 0; } }`);

    expect(styles.a).toEqual({opacity: 1, "starting:opacity": 0});
  });
});
