import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

describe("nesting", () => {
  test("nested &:hover is lowered", () => {
    const {styles} = extract(`.a { width: 1px; &:hover { width: 2px; } }`);

    expect(styles).toEqual({a: {width: 1, _rank: 1}, "a:hover": {width: 2, _rank: 2}});
  });

  test("@media nested in a rule is lowered", () => {
    const {mq} = extract(`.a { width: 1px; @media (min-width: 10px) { width: 2px; } }`);

    expect(mq).toEqual({"(min-width: 10px)": {a: {width: 2, _rank: 2}}});
  });

  test("& used twice under a parent list pairs every parent with every other", () => {
    const {styles} = extract(`.a, .b { & + & { width: 1px; } }`);

    expect(Object.keys(styles).sort()).toEqual([".a + .a", ".a + .b", ".b + .a", ".b + .b"]);
    expect(styles[".a + .b"]).toEqual({width: 1, _target: "b", _when: {up: [{classes: ["a"], rel: "next"}]}});
  });

  test("& inside :not() stands for the whole parent list", () => {
    const {styles} = extract(`.a, .b { :not(&) { width: 1px; } }`);

    expect(Object.values(styles)).toEqual([{width: 1, _target: "*", _when: {is: {not: [{self: ["a"]}, {self: ["b"]}]}}}]);
  });

  test("& inside :is() is replaced by the parent", () => {
    const {styles} = extract(`.p { :is(&, .q) .c { width: 1px; } }`);

    expect(styles).toEqual({
      ".p .c": {width: 1, _target: "c", _when: {up: [{classes: ["p"]}]}},
      ".q .c": {width: 1, _target: "c", _when: {up: [{classes: ["q"]}]}},
    });
  });
});
