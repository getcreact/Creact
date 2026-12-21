import {describe, expect, test} from "bun:test";

import {extract, summaryOf} from "./support/extract";

describe("ancestor selectors: sibling, attribute, type and structural steps", () => {
  test(".a + .c steps to the previous sibling", () => {
    const {styles} = extract(`.a + .c { width: 1px; }`);

    expect(styles).toEqual({".a + .c": {width: 1, _target: "c", _when: {up: [{classes: ["a"], rel: "next"}]}}});
  });

  test(".a ~ .c steps to any earlier sibling", () => {
    const {styles} = extract(`.a ~ .c { width: 1px; }`);

    expect(styles[".a ~ .c"]?._when).toEqual({up: [{classes: ["a"], rel: "sibling"}]});
  });

  test("attribute, id and type ancestors become step conditions", () => {
    const {styles} = extract(`[data-x] .c { width: 1px; } #id .c { width: 2px; } div .c { width: 3px; }`);

    expect(styles["&[data-x] .c"]?._when).toEqual({up: [{classes: [], attrs: [["data-x"]]}]});
    expect(styles['&[id="id"] .c']?._when).toEqual({up: [{classes: [], attrs: [["id", "=", "id"]]}]});
    expect(styles["&div .c"]?._when).toEqual({up: [{classes: [], tag: "div"}]});
  });

  test("a structural ancestor keeps its pseudo-class", () => {
    const {styles} = extract(`.a:nth-child(2) .c { width: 1px; }`);

    expect(styles[".a:nth-child(2) .c"]?._when).toEqual({
      up: [{classes: ["a"], pseudo: [{nth: "child", a: 0, b: 2}]}],
    });
  });

  test("mixed combinators keep each step's own relation", () => {
    const {styles} = extract(`.a > .b + .c { width: 1px; } .a + .b .c { width: 2px; } .a ~ .b > .c { width: 3px; }`);

    expect(styles[".a > .b + .c"]?._when).toEqual({
      up: [
        {classes: ["b"], rel: "next"},
        {classes: ["a"], child: true},
      ],
    });
    expect(styles[".a + .b .c"]?._when).toEqual({
      up: [{classes: ["b"]}, {classes: ["a"], rel: "next"}],
    });
    expect(styles[".a ~ .b > .c"]?._when).toEqual({
      up: [
        {classes: ["b"], child: true},
        {classes: ["a"], rel: "sibling"},
      ],
    });
  });

  test("a sibling step keeps its state", () => {
    const {styles} = extract(`.a:hover + .c { width: 1px; }`);

    expect(styles[".a:hover + .c"]?._when).toEqual({
      up: [{classes: ["a"], state: "hover", rel: "next"}],
    });
  });

  test("the same class on both sides of + stays one entry", () => {
    const {styles} = extract(`.c + .c { width: 1px; }`);

    expect(styles).toEqual({".c + .c": {width: 1, _target: "c", _when: {up: [{classes: ["c"], rel: "next"}]}}});
  });

  test(".p * targets every descendant", () => {
    const {styles} = extract(`.p * { width: 1px; }`);

    expect(styles).toEqual({".p *": {width: 1, _target: "*", _when: {up: [{classes: ["p"]}]}}});
  });

  test("::before under an ancestor is dropped and counted", () => {
    const css = `.p .c::before { content: ""; width: 1px; }`;

    expect(extract(css).styles).toEqual({});
    expect(summaryOf(css)).toBe("dropped 1 unsupported features (1 unsupported selectors or at-rules)");
  });
});
