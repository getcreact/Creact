import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {patchNumberLocaleMethods} from "../src/globals/intl/number/number-patches.js";

describe("patchNumberLocaleMethods", () => {
  const numberToLocaleString = Object.getOwnPropertyDescriptor(Number.prototype, "toLocaleString");
  const bigintToLocaleString = Object.getOwnPropertyDescriptor(BigInt.prototype, "toLocaleString");

  beforeEach(() => patchNumberLocaleMethods());

  afterEach(() => {
    if (numberToLocaleString) Object.defineProperty(Number.prototype, "toLocaleString", numberToLocaleString);
    if (bigintToLocaleString) Object.defineProperty(BigInt.prototype, "toLocaleString", bigintToLocaleString);
  });

  test("Number toLocaleString formats with the given locale", () => {
    expect((1234.5).toLocaleString("de-DE")).toBe("1.234,5");
  });

  test("Number toLocaleString takes format options", () => {
    expect((0.5).toLocaleString("en-US", {style: "percent"})).toBe("50%");
  });

  test("BigInt toLocaleString keeps every digit", () => {
    expect(12345678901234567890n.toLocaleString("en-US")).toBe("12,345,678,901,234,567,890");
  });

  test("the patched method declares no parameters", () => {
    expect(Number.prototype.toLocaleString.length).toBe(0);
  });

  test("a string receiver throws a TypeError", () => {
    expect(() => Number.prototype.toLocaleString.call("1")).toThrow(TypeError);
  });

  test("a Number object receiver is unwrapped", () => {
    expect(Number.prototype.toLocaleString.call(Object(5), "en-US")).toBe("5");
  });

  test("Number.prototype itself is accepted as a Number receiver", () => {
    expect(Number.prototype.toLocaleString.call(Number.prototype, "en-US")).toBe("0");
  });

  test("the receiver is checked before the locale is read", () => {
    expect(() => Number.prototype.toLocaleString.call("1", "en-!!")).toThrow(TypeError);
  });
});
