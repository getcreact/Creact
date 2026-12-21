import {describe, expect, test} from "bun:test";

import {intersectRanges, isUnbounded, notCondition, orConditions, rangeKey, rangeWithin, strictlyAbove, strictlyBelow} from "../src/cascade/conditions";

const PHONE = {maxWidth: 600, features: ["hover: none", "pointer: coarse"]};

describe("rangeWithin", () => {
  test.each([
    [PHONE, {features: ["hover: none"]}, true],
    [PHONE, {maxWidth: 800, features: ["pointer: coarse"]}, true],
    [{maxWidth: 600}, {features: ["hover: none"]}, false],
    [{features: ["not hover"]}, {features: ["not hover"]}, true],
    [{features: ["hover"]}, {features: ["not hover"]}, false],
  ])("%p within %p is %p", (region, range, within) => {
    expect(rangeWithin(region, range)).toBe(within);
  });
});

describe("intersectRanges", () => {
  test("unions the atoms with the bounds", () => {
    expect(intersectRanges({features: ["hover: none"]}, {minWidth: 5})).toEqual({minWidth: 5, features: ["hover: none"]});
  });

  test("sorts the united atoms", () => {
    expect(intersectRanges({features: ["pointer"]}, {features: ["hover"]})).toEqual({features: ["hover", "pointer"]});
  });

  test.each([
    [PHONE, {features: ["pointer: fine"]}],
    [PHONE, {features: ["not hover: none"]}],
    [PHONE, {features: ["hover"]}],
    [PHONE, {features: ["not pointer"]}],
    [{features: ["prefers-color-scheme: dark"]}, {features: ["prefers-color-scheme: light"]}],
  ])("rejects the contradiction %p and %p", (first, second) => {
    expect(intersectRanges(first, second)).toBeNull();
  });
});

describe("strict bounds", () => {
  test.each([
    [600, 600.02],
    [0.1, 0.12],
  ])("strictlyAbove(%p) is %p", (bound, expected) => {
    expect(strictlyAbove(bound)).toBe(expected);
  });

  test.each([
    [600, 599.98],
    [0.3, 0.28],
  ])("strictlyBelow(%p) is %p", (bound, expected) => {
    expect(strictlyBelow(bound)).toBe(expected);
  });
});

describe("orConditions", () => {
  const wide = {minWidth: 900};
  const touch = {features: ["pointer: coarse"]};

  test("keeps the order of the first condition and skips ranges it already has", () => {
    expect(orConditions([wide, touch], [{features: ["pointer: coarse"]}, PHONE])).toEqual([wide, touch, PHONE]);
  });

  test.each([
    [[], [wide]],
    [[wide], []],
  ])("with an empty side gives the other side", (first, second) => {
    expect(orConditions(first, second)).toEqual([wide]);
  });
});

describe("atoms as bounds", () => {
  test.each([
    [[], true],
    [["hover"], false],
  ])("a range with atoms %p is unbounded: %p", (features, unbounded) => {
    expect(isUnbounded({features})).toBe(unbounded);
  });

  test("atoms serialize after the size bounds", () => {
    expect(rangeKey({minWidth: 5, features: ["prefers-color-scheme: dark", "not hover"]})).toBe("(min-width: 5px) and (not (hover)) and (prefers-color-scheme: dark)");
  });
});

describe("notCondition", () => {
  test("applies De Morgan over bounds and atoms", () => {
    expect(notCondition([PHONE]).map(rangeKey)).toEqual(["(min-width: 600.02px)", "(not (hover: none))", "(not (pointer: coarse))"]);
  });

  test("negating always gives never", () => {
    expect(notCondition([{}])).toEqual([]);
  });

  test("negating never gives always", () => {
    expect(notCondition([])).toEqual([{}]);
  });

  test("negating several ranges intersects their negations", () => {
    expect(notCondition([{maxWidth: 600}, {features: ["hover"]}]).map(rangeKey)).toEqual(["(min-width: 600.02px) and (not (hover))"]);
  });

  test("negating an atom and its negation gives never", () => {
    expect(notCondition([{features: ["hover"]}, {features: ["not hover"]}])).toEqual([]);
  });

  test("a double negation of atoms gives the condition back", () => {
    const touch = {features: ["hover: none", "pointer: coarse"]};

    expect(notCondition(notCondition([touch])).map(rangeKey)).toEqual([rangeKey(touch)]);
  });
});
