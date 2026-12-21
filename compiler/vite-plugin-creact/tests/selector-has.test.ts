import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";
import {whenOfWidth} from "./support/style-entries";

describe("selector parsing: :has()", () => {
  test("keeps its relative selector", () => {
    const {styles} = extract(`.card:has(> img) { width: 1px; } .row:has(:checked) { width: 2px; }`);

    expect(whenOfWidth(styles, 1)).toEqual({is: {has: [{rel: "child", sel: {is: {tag: "img"}}}]}});
    expect(whenOfWidth(styles, 2)).toEqual({is: {has: [{rel: "desc", sel: {is: {state: "checked"}}}]}});
  });

  test("reads its leading combinator and an optional :scope", () => {
    const {styles} = extract(`.p:has(> .a) { width: 1px; } .q:has(+ .a) { width: 2px; } .r:has(:scope > .a) { width: 3px; }`);

    expect(whenOfWidth(styles, 1)).toEqual({is: {has: [{rel: "child", sel: {self: ["a"]}}]}});
    expect(whenOfWidth(styles, 2)).toEqual({is: {has: [{rel: "next", sel: {self: ["a"]}}]}});
    expect(whenOfWidth(styles, 3)).toEqual({is: {has: [{rel: "child", sel: {self: ["a"]}}]}});
  });

  test("with several arguments matches any of them", () => {
    const {styles} = extract(`.p:has(.a, .b) { width: 1px; }`);

    expect(whenOfWidth(styles, 1)).toEqual({
      is: {
        any: [[{is: {has: [{rel: "desc", sel: {self: ["a"]}}]}}, {is: {has: [{rel: "desc", sel: {self: ["b"]}}]}}]],
      },
    });
  });

  test("with several compounds is dropped with a reason", () => {
    const {styles, warnings} = extract(`.a:has(.b .c) { width: 1px; }`);

    expect(styles).toEqual({});
    expect(warnings).toEqual(["[creact] test.css:1:1  .a:has(.b .c)  dropped: selector dropped: :has() with more than one compound is not supported [unsupported-rule]"]);
  });

  test("around an :is() list is dropped with a reason", () => {
    const {styles, warnings} = extract(`.p:has(:is(.a, .b)) { width: 1px; }`);

    expect(styles).toEqual({});
    expect(warnings).toEqual(["[creact] test.css:1:1  .p:has(:is(.a, .b))  dropped: selector dropped: :has() argument expands to several selectors [unsupported-rule]"]);
  });
});
