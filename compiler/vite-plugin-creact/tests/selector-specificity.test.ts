import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";
import {rankOfWidth} from "./support/style-entries";

describe("selector parsing: specificity", () => {
  test(":not() counts its most specific argument", () => {
    const {styles} = extract(`.a:not(#x) { width: 1px; } .a.b.c { width: 2px; }`);

    expect(rankOfWidth(styles, 1)).toBe(2);
    expect(rankOfWidth(styles, 2)).toBe(1);
  });

  test(":where() counts nothing", () => {
    const {styles} = extract(`:where(#y) { width: 1px; } div { width: 2px; }`);

    expect(rankOfWidth(styles, 1)).toBe(1);
    expect(rankOfWidth(styles, 2)).toBe(2);
  });

  test(":has() counts its argument's specificity", () => {
    const {styles} = extract(`.a:has(img) { width: 1px; } .a:has(.b) { width: 2px; } .a:has(#x) { width: 3px; } .a { width: 4px; }`);

    expect([4, 1, 2, 3].map((width) => rankOfWidth(styles, width))).toEqual([1, 2, 3, 4]);
  });

  test(":has(:where()) counts nothing, so a later bare rule overrides it", () => {
    const {styles} = extract(`.a:has(:where(.b)) { width: 1px; } .a { width: 2px; }`);

    expect(styles.a).toEqual({width: 2});
    expect(Object.values(styles).filter((entry) => entry.width === 1)).toEqual([]);
  });

  test(":nth-child() counts one class plus its most specific of-selector", () => {
    const {styles} = extract(`.a:nth-child(2 of #x) { width: 1px; } .a.b.c.d { width: 2px; } li:nth-child(2 of li) { width: 3px; } .x.y { width: 4px; }`);

    expect(rankOfWidth(styles, 1)).toBeGreaterThan(rankOfWidth(styles, 2) as number);
    expect(rankOfWidth(styles, 3)).toBeLessThan(rankOfWidth(styles, 4) as number);
  });

  test(":nth-child() without of weighs one class", () => {
    const {styles} = extract(`.a:nth-child(2) { width: 1px; } .a.b { width: 2px; } .c.d { width: 3px; } .c:nth-child(2) { width: 4px; }`);

    expect(rankOfWidth(styles, 1)).toBeLessThan(rankOfWidth(styles, 2) as number);
    expect(rankOfWidth(styles, 4)).toBeGreaterThan(rankOfWidth(styles, 3) as number);
  });

  test(":is() drops only the alternatives that name a second element type", () => {
    const {styles, warnings} = extract(`div:is(span, .x) { width: 1px; }`);

    expect(styles).toEqual({"&div.x": {width: 1, _target: "x", _when: {is: {tag: "div"}}}});
    expect(warnings).toEqual([]);
  });

  test(":is() whose every alternative names a second element type is dropped", () => {
    const {styles, warnings} = extract(`h1:is(h2, h3) { width: 1px; }`);

    expect(styles).toEqual({});
    expect(warnings).toEqual(["[creact] test.css:1:1  h1:is(h2, h3)  dropped: selector dropped: compound names two element types [unsupported-rule]"]);
  });

  test(":is() gives every alternative the weight of its most specific argument", () => {
    const {styles} = extract(`:is(#a, .b) { width: 1px; } .a.b.c { width: 2px; }`);
    const classRank = styles[".a.b.c"]?._rank as number;

    expect(styles.b?._rank).toBeGreaterThan(classRank);
    expect(styles['&[id="a"]']?._rank).toBeGreaterThan(classRank);
  });

  test(":scope and :defined only add specificity to a class rule", () => {
    const {styles} = extract(`:scope.a { width: 1px; } .a { width: 2px; } :defined.b { width: 3px; } .b { width: 4px; }`);

    expect(styles).toEqual({a: {width: 1, _rank: 1}, b: {width: 3, _rank: 2}});
  });
});
