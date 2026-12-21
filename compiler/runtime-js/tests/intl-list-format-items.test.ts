import {describe, expect, test} from "bun:test";

import {CrListFormat} from "../src/globals/intl/list-format.js";

function* countToTwo(): Generator<string> {
  yield "one";
  yield "two";
}

function iterableClosingInto(onClose: () => void): Iterable<string> {
  return {
    [Symbol.iterator]: () => ({
      next: () => ({value: 7 as unknown as string, done: false}),
      return: () => {
        onClose();

        return {value: undefined, done: true};
      },
    }),
  };
}

describe("Intl.ListFormat items", () => {
  const format = new CrListFormat("en-US");

  test("accepts a Set", () => {
    expect(format.format(new Set(["x", "y", "z"]))).toBe("x, y, and z");
  });

  test("accepts a generator", () => {
    expect(format.format(countToTwo())).toBe("one and two");
  });

  test("iterates a string by character", () => {
    expect(format.format("abc" as unknown as Iterable<string>)).toBe("a, b, and c");
  });

  test("formats no items as an empty string", () => {
    expect(format.format()).toBe("");
  });

  test("formats undefined items as an empty string", () => {
    expect(format.format(undefined)).toBe("");
  });

  test.each([
    ["a number item", [1]],
    ["a null item", ["a", null]],
    ["a number", 5],
    ["null", null],
  ])("format rejects %s", (_label, items) => {
    expect(() => format.format(items as unknown as string[])).toThrow(TypeError);
  });

  test("formatToParts rejects an object item", () => {
    expect(() => format.formatToParts([{}] as unknown as string[])).toThrow(TypeError);
  });

  test("closes the iterator when an item is rejected", () => {
    let closed = false;

    expect(() =>
      format.format(
        iterableClosingInto(() => {
          closed = true;
        }),
      ),
    ).toThrow(TypeError);
    expect(closed).toBe(true);
  });
});
