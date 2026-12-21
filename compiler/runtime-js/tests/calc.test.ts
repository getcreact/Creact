import {describe, expect, test} from "bun:test";

import resolveCalc from "../src/reconciler/style/calc.js";
import type {CrCalcVal} from "../src/reconciler/style/types.js";

const CASES: [string, CrCalcVal | null][] = [
  ["calc(10px + 5px)", {kind: "px", v: 15}],
  ["calc(100% - 20px)", {kind: "mix", pct: 100, px: -20}],
  ["calc(2 * 10px)", {kind: "px", v: 20}],
  ["calc(10px * 2)", {kind: "px", v: 20}],
  ["calc(10px / 2)", {kind: "px", v: 5}],
  ["calc(10px / 0)", {kind: "expr", s: "calc(10px / 0)"}],
  ["calc(50% / 2)", {kind: "pct", v: 25}],
  ["calc(1rem + 2px)", {kind: "expr", s: "calc(1rem + 2px)"}],
  ["calc(10px+5px)", null],
  ["calc((10px + 5px) * 2)", {kind: "px", v: 30}],
  ["calc(calc(1px + 2px) * 3)", {kind: "px", v: 9}],
  ["calc(-5px + 10px)", {kind: "px", v: 5}],
  ["calc(.5 * 10px)", {kind: "px", v: 5}],
  ["calc(1.5em)", {kind: "expr", s: "1.5em"}],
  ["calc(10PX + 1px)", {kind: "px", v: 11}],
  ["calc( 10px )", {kind: "px", v: 10}],
  ["calc()", null],
  ["calc(10px + )", null],
  ["calc(10px 5px)", null],
  ["calc(3 + 4)", {kind: "num", v: 7}],
  ["calc(3 + 4px)", {kind: "px", v: 7}],
  ["calc(4px + 3)", {kind: "px", v: 7}],
  ["calc(3 + 4%)", {kind: "pct", v: 7}],
  ["calc(4% - 3)", {kind: "pct", v: 1}],
  ["calc(10% * 10%)", {kind: "expr", s: "calc(10% * 10%)"}],
  ["calc(2 * 3 * 4px)", {kind: "px", v: 24}],
  ["calc(10px * 2px)", {kind: "expr", s: "calc(10px * 2px)"}],
  ["calc(1e3px)", null],
  ["calc(10vw - 20px)", {kind: "expr", s: "calc(10vw - 20px)"}],
  ["calc(100vh / 2)", {kind: "expr", s: "calc(100vh / 2)"}],
  ["CALC(10px + 1px)", {kind: "px", v: 11}],
  ["calc (10px)", {kind: "px", v: 10}],
  ["calc(10px - -5px)", {kind: "px", v: 15}],
  ["calc(+5px)", {kind: "px", v: 5}],
  ["calc(10px - 5)", {kind: "px", v: 5}],
  ["calc(5 - 10px)", {kind: "px", v: -5}],
  ["calc(4px / 2px)", {kind: "expr", s: "calc(4px / 2px)"}],
  ["calc(2 / 4px)", {kind: "expr", s: "calc(2 / 4px)"}],
  ["calc(1em * 2)", {kind: "expr", s: "calc(1em * 2)"}],
  ["calc(2 * 1em)", {kind: "expr", s: "calc(2 * 1em)"}],
  ["calc(1em / 2)", {kind: "expr", s: "calc(1em / 2)"}],
  ["calc(1em + 1em)", {kind: "expr", s: "calc(1em + 1em)"}],
  ["calc(10px + 5%)", {kind: "mix", pct: 5, px: 10}],
  ["calc(5% + 10px)", {kind: "mix", pct: 5, px: 10}],
  ["calc((100% - 16px) / 2)", {kind: "mix", pct: 50, px: -8}],
  ["calc(2 * (10% + 1px))", {kind: "mix", pct: 20, px: 2}],
  ["calc(50% + 10px - 10px)", {kind: "pct", v: 50}],
  ["calc(10px + 5% - 5%)", {kind: "px", v: 10}],
  ["calc((10% + 1px) * 1%)", {kind: "expr", s: "calc(calc(10% + 1px) * 1%)"}],
  ["calc(10px\t+\n5px)", {kind: "px", v: 15}],
  ["calc(10px + 5px) extra", null],
  ["calc(10px + (5px)", null],
  ["calc(1.px)", {kind: "px", v: 1}],
  ["calc(.px)", null],
  ["calc(-.5px)", {kind: "px", v: -0.5}],
  ["calc(3 - 1 - 1)", {kind: "num", v: 1}],
  ["calc(8 / 2 / 2)", {kind: "num", v: 2}],
  ["calc(10px * (2 + 3))", {kind: "px", v: 50}],
  ["calc( (2) )", {kind: "num", v: 2}],
  ["calc(10deg)", {kind: "expr", s: "10deg"}],
  ["calc(50%)", {kind: "pct", v: 50}],
  ["calc(0)", {kind: "num", v: 0}],
  ["calc(10px -5px)", null],
  ["calc(10px- 5px)", null],
];

describe("resolveCalc", () => {
  test.each(CASES)("%s resolves to %p", (input, expected) => {
    expect(resolveCalc(input)).toEqual(expected);
  });
});

describe("resolveCalc with em as a percentage of the parent font size", () => {
  test("a mixed em and px calc keeps both parts", () => {
    expect(resolveCalc("calc(1em + 2px)", {emAsPercent: true})).toEqual({kind: "mix", pct: 100, px: 2});
  });

  test("a lone em value becomes a percentage", () => {
    expect(resolveCalc("calc(1.5em)", {emAsPercent: true})).toEqual({kind: "pct", v: 150});
  });
});
