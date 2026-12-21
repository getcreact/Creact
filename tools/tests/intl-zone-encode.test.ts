import {describe, expect, test} from "bun:test";

import {encodeEras, encodeTransition} from "../generate/intl/zones/encode.ts";
import type {Era} from "../generate/intl/zones/types.ts";
import {HISTORY_START} from "./support/zone-history.ts";
import {APRIL_TO_OCTOBER} from "./support/zone-transitions.ts";

describe("encodeTransition", () => {
  test("base-36 fields joined by dots", () => {
    expect(encodeTransition({m: 3, wd: 0, day: 0, time: 120})).toBe("3.0.0.3c");
    expect(encodeTransition({m: 11, wd: 6, day: 22, time: 1440})).toBe("b.6.m.140");
  });

  test("a negative time keeps its sign", () => {
    expect(encodeTransition({m: 4, wd: 0, day: 1, time: -60})).toBe("4.0.1.-1o");
  });
});

describe("encodeEras", () => {
  test("offsets and rules, with steps in quarter hours from the previous start", () => {
    const rules: string[] = [];
    const eras: Era[] = [
      {from: HISTORY_START, offset: 60, daylight: false},
      {from: Date.UTC(1977, 3, 3, 1), offset: 60, rule: {...APRIL_TO_OCTOBER, std: 60, dst: 120}},
      {from: Date.UTC(1981, 2, 29, 1), offset: 120, daylight: true},
    ];

    expect(encodeEras(eras, Date.UTC(1981, 8, 27, 1), rules)).toBe("1o 5g84:1o/0 2zuo:3c+ dhc");
    expect(rules).toEqual(["4.0.1.3c/a.0.0.3c/1o"]);
  });

  test("a step that is no whole quarter hour is written in minutes", () => {
    const eras: Era[] = [{from: HISTORY_START, offset: -45, daylight: false}];

    expect(encodeEras(eras, Date.UTC(1972, 0, 7, 0, 44), [])).toBe("-19 ~mpt8");
  });
});
