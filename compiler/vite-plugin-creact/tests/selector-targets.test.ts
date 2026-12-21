import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

const ROOT_PROBLEM = "creact's root element only matches as plain :root / html / body";

const CONDITIONAL_ROOT_ANCESTORS = [":root:has(.open) .x", "html:not(.a) .x", "body:first-child .x", "div:root .x", ":root.dark .x", "html[data-k] .x"];

describe("selector targets", () => {
  test("html .a is one bare root step", () => {
    const {styles} = extract(`html .a { width: 1px; }`);

    expect(styles).toEqual({"&:root .a": {width: 1, _target: "a", _when: {up: [{classes: [], root: true}]}}});
  });

  test("the root element as the subject of a longer selector is dropped", () => {
    const {styles, warnings} = extract(`.a html { width: 1px; }`);

    expect(styles).toEqual({});
    expect(warnings).toEqual(["[creact] test.css:1:1  .a html  dropped: selector dropped: selector targets the root element [unsupported-rule]"]);
  });

  test.each(CONDITIONAL_ROOT_ANCESTORS)("a root ancestor with a condition, %s, is dropped, never always-on", (selector) => {
    const {styles, warnings} = extract(`${selector} { width: 1px; }`);

    expect(styles).toEqual({});
    expect(warnings.join("\n")).toContain(ROOT_PROBLEM);
  });

  test(":is() with a combinator before the subject adds its steps", () => {
    const {styles} = extract(`:is(.a .b) .c { width: 1px; }`);

    expect(styles).toEqual({".a .b .c": {width: 1, _target: "c", _when: {up: [{classes: ["b"]}, {classes: ["a"]}]}}});
  });

  test(":is() with a combinator on the subject splits into self and steps", () => {
    const {styles} = extract(`.c:is(.a .b) { width: 1px; }`);

    expect(styles).toEqual({".a .c.b": {width: 1, _target: "c", _when: {self: ["b"], up: [{classes: ["a"]}]}}});
  });

  test(":is() around a pseudo-element is dropped", () => {
    const {styles} = extract(`:is(.a::placeholder) { color: red; }`);

    expect(styles).toEqual({});
  });

  test("nth tests print as CSS in the rule key", () => {
    const {styles} = extract(`li:nth-last-of-type(odd) { width: 1px; } .a:nth-child(-n+3) { width: 2px; } .b:nth-of-type(2n-1) { width: 3px; }`);

    expect(Object.keys(styles).sort()).toEqual(["&li:nth-last-of-type(2n+1)", ".a:nth-child(-n+3)", ".b:nth-of-type(2n-1)"]);
  });
});
