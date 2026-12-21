import {describe, expect, test} from "bun:test";

import {inputVerdict, isDefaultPrevented, isStopped} from "../src/reconciler/input-verdict.js";

describe("inputVerdict", () => {
  test("packs stopped and default-prevented into bits", () => {
    expect(inputVerdict(false, false)).toBe(0);
    expect(inputVerdict(true, false)).toBe(1);
    expect(inputVerdict(false, true)).toBe(2);
    expect(inputVerdict(true, true)).toBe(3);
  });
});

describe("isStopped", () => {
  test("reads the stopped bit of a number", () => {
    expect(isStopped(1)).toBe(true);
    expect(isStopped(3)).toBe(true);
    expect(isStopped(2)).toBe(false);
  });

  test("accepts true, false and a missing verdict", () => {
    expect(isStopped(true)).toBe(true);
    expect(isStopped(false)).toBe(false);
    expect(isStopped(undefined)).toBe(false);
  });
});

describe("isDefaultPrevented", () => {
  test("reads the default-prevented bit of a number only", () => {
    expect(isDefaultPrevented(2)).toBe(true);
    expect(isDefaultPrevented(3)).toBe(true);
    expect(isDefaultPrevented(1)).toBe(false);
    expect(isDefaultPrevented(true)).toBe(false);
  });
});
