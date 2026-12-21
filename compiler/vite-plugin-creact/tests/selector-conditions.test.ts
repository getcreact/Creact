import {describe, expect, test} from "bun:test";

import type {CrResolvedOptions} from "../src/types";
import {extract} from "./support/extract";
import {whenOfWidth} from "./support/style-entries";

function droppedReasons(css: string, options: Partial<CrResolvedOptions> = {}): string {
  return extract(css, options).warnings.join("\n");
}

describe("selector parsing: compound conditions", () => {
  test("several pseudo-classes in one compound become one context rule", () => {
    const {styles} = extract(`.a:hover:focus { width: 1px; }`);

    expect(styles).toEqual({".a:hover:focus": {width: 1, _target: "a", _when: {is: {states: ["hover", "focus"]}}}});
  });

  test.each(["focus-visible", "disabled", "focus-within", "invalid", "valid", "user-invalid", "user-valid"])(":%s is an element state, not a class variant", (state) => {
    const {styles} = extract(`.a:${state} { width: 1px; }`);

    expect(styles[`.a:${state}`]?._when).toEqual({is: {state}});
  });

  test("attribute operators and the i flag become attrs conditions", () => {
    const {styles} = extract(`[data-x^="a" i] { width: 1px; } [aria-busy] { width: 2px; }`);

    expect(styles['&[data-x^="a" i]']?._when).toEqual({is: {attrs: [["data-x", "^=", "a", "i"]]}});
    expect(styles["&[aria-busy]"]?._when).toEqual({is: {attrs: [["aria-busy"]]}});
  });

  test("a type selector anchors on the universal target with a tag condition", () => {
    const {styles} = extract(`h1 { width: 2px; }`);

    expect(styles).toEqual({"&h1": {width: 2, _target: "*", _when: {is: {tag: "h1"}}}});
  });

  test("a type selector with a class anchors on the class", () => {
    const {styles} = extract(`button.primary:hover { width: 1px; }`);

    expect(styles).toEqual({"&button.primary:hover": {width: 1, _target: "primary:hover", _when: {is: {tag: "button"}}}});
  });

  test("a bare class key never collides with a type selector key", () => {
    const {styles} = extract(`.h1 { width: 1px; } h1 { width: 2px; }`);

    expect(styles).toEqual({
      h1: {width: 1, _rank: 2},
      "&h1": {width: 2, _rank: 1, _target: "*", _when: {is: {tag: "h1"}}},
    });
  });

  test("nth-last-of-type and only-child become pseudo conditions", () => {
    const {styles} = extract(`li:nth-last-of-type(odd) { width: 1px; } .x:only-child { width: 2px; }`);

    expect(styles["&li:nth-last-of-type(2n+1)"]?._when).toEqual({
      is: {tag: "li", pseudo: [{nth: "last-of-type", a: 2, b: 1}]},
    });
    expect(styles[".x:only-child"]?._when).toEqual({is: {pseudo: ["only-child"]}});
  });

  test(":nth-child(an+b of S) keeps every selector of the list", () => {
    const {styles} = extract(`.x:nth-child(odd of .a, .b) { width: 1px; }`);

    expect(whenOfWidth(styles, 1)).toEqual({
      is: {pseudo: [{nth: "child", a: 2, b: 1, of: [{self: ["a"]}, {self: ["b"]}]}]},
    });
  });

  test(":is() with a combinator past the first compound keeps a nested condition", () => {
    const {styles} = extract(`.x .y:is(.p > .q) { width: 1px; }`);

    expect(whenOfWidth(styles, 1)).toEqual({
      is: {any: [[{self: ["q"], up: [{classes: ["p"], child: true}]}]]},
      up: [{classes: ["x"]}],
    });
  });

  test(":not() keeps a complex argument", () => {
    const {styles} = extract(`.x:not(.a .b) { width: 1px; }`);

    expect(whenOfWidth(styles, 1)).toEqual({
      is: {not: [{self: ["b"], up: [{classes: ["a"]}]}]},
    });
  });

  test(":not() of a pseudo-class that is not enabled is dropped with a reason", () => {
    expect(droppedReasons(`.x:not(:hover) { width: 1px; }`, {variantPseudos: ["focus"]})).toBe(
      "[creact] test.css:1:1  .x:not(:hover)  dropped: selector dropped: :not() argument: pseudo-class :hover not enabled [unsupported-rule]",
    );
  });

  test("dash-match and any-namespace selectors match", () => {
    const {styles} = extract(`[a|="x"] { width: 1px; } *|div { width: 2px; }`);

    expect(whenOfWidth(styles, 1)).toEqual({is: {attrs: [["a", "|=", "x"]]}});
    expect(whenOfWidth(styles, 2)).toEqual({is: {tag: "div"}});
  });

  test("named namespaces are dropped with a reason", () => {
    expect(droppedReasons(`svg|rect { width: 1px; } [xlink|href] { width: 2px; }`)).toBe(
      [
        "[creact] test.css:1:1  svg|rect  dropped: selector dropped: namespaced selector [unsupported-rule]",
        "[creact] test.css:1:26  [xlink|href]  dropped: selector dropped: namespaced attribute selector [unsupported-rule]",
      ].join("\n"),
    );
  });

  test("selectors that can never match are dropped with a reason", () => {
    const reasons = droppedReasons(`div.a::placeholder:hover { width: 1px; } .a:visited { width: 2px; } .a:is(h1):is(h2) { width: 3px; }`);

    expect(reasons).toContain("selector continues after a pseudo-element");
    expect(reasons).toContain("pseudo-class :visited never matches in creact");
    expect(reasons).toContain("compound names two element types");
  });

  test("unknown pseudo-classes and pseudo-elements are reported by name", () => {
    const reasons = droppedReasons(`.a:foo(x) { width: 1px; } .a::-moz-thing { width: 2px; } .a::baz(x) { width: 3px; }`);

    expect(reasons).toContain("pseudo-class :foo not supported");
    expect(reasons).toContain("pseudo-element ::-moz-thing not supported");
    expect(reasons).toContain("pseudo-element ::baz not supported");
  });
});
