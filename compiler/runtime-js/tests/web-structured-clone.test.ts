import {describe, expect, test} from "bun:test";

import {crStructuredClone, installStructuredClone} from "../src/globals/structured-clone.js";
import {clone} from "./support/structured-clone-calls.js";

describe("crStructuredClone primitives", () => {
  test.each([undefined, null, true, false, 0, 1.5, "str", 10n, Number.POSITIVE_INFINITY])("returns %p as is", (value) => {
    expect(clone(value)).toBe(value);
  });

  test("keeps negative zero", () => {
    expect(Object.is(clone(-0), -0)).toBe(true);
  });

  test("keeps NaN", () => {
    expect(clone(Number.NaN)).toBeNaN();
  });

  test("requires an argument", () => {
    expect(() => (crStructuredClone as () => unknown)()).toThrow(TypeError);
  });
});

describe("crStructuredClone primitive wrappers", () => {
  test("a Boolean wrapper stays an object", () => {
    const wrapped = clone(Object(true)) as boolean;
    expect(typeof wrapped).toBe("object");
    expect(wrapped.valueOf()).toBe(true);
  });

  test.each([3, "s", 5n])("a wrapper of %p keeps its value", (value) => {
    const wrapped = clone(Object(value)) as {valueOf(): unknown};
    expect(typeof wrapped).toBe("object");
    expect(wrapped.valueOf()).toBe(value);
  });
});

describe("crStructuredClone dates and regular expressions", () => {
  test("a Date is copied with its time", () => {
    const date = new Date(1700000000000);
    const copy = clone(date);
    expect(copy).not.toBe(date);
    expect(copy.getTime()).toBe(date.getTime());
  });

  test("an invalid Date stays invalid", () => {
    expect(clone(new Date(Number.NaN)).getTime()).toBeNaN();
  });

  test("a RegExp is copied with its source and flags and lastIndex reset", () => {
    const pattern = /ab+c/giu;
    pattern.lastIndex = 3;
    const copy = clone(pattern);
    expect(copy).not.toBe(pattern);
    expect([copy.source, copy.flags, copy.lastIndex]).toEqual(["ab+c", "giu", 0]);
  });
});

describe("crStructuredClone plain objects", () => {
  test("a class instance becomes a plain object with its own fields", () => {
    class Point {
      x = 1;
      y = 2;
      get sum(): number {
        return this.x + this.y;
      }
    }
    const copy = clone(new Point()) as unknown;
    expect(Object.getPrototypeOf(copy)).toBe(Object.prototype);
    expect(copy).toEqual({x: 1, y: 2});
  });

  test("only own enumerable string keys are copied, getters as values", () => {
    const source: Record<string | symbol, unknown> = {a: 1, [Symbol("s")]: 2};
    Object.defineProperty(source, "hidden", {value: 3, enumerable: false});
    Object.defineProperty(source, "computed", {get: () => 4, enumerable: true});
    const copy = clone(source);
    expect(Object.getOwnPropertySymbols(copy)).toEqual([]);
    expect(Object.keys(copy)).toEqual(["a", "computed"]);
    expect(Object.getOwnPropertyDescriptor(copy, "computed")?.value).toBe(4);
  });

  test("a null-prototype object becomes an ordinary object", () => {
    const source = Object.create(null) as Record<string, number>;
    source.a = 1;
    const copy = clone(source);
    expect(Object.getPrototypeOf(copy)).toBe(Object.prototype);
    expect(copy).toEqual({a: 1});
  });

  test("private fields are not copied", () => {
    class Secret {
      #hidden = 1;
      visible = 2;
      peek(): number {
        return this.#hidden;
      }
    }
    expect(clone(new Secret()) as unknown).toEqual({visible: 2});
  });
});

describe("crStructuredClone arrays and collections", () => {
  test("an array keeps holes, length and extra properties like native", () => {
    const array: unknown[] & {extra?: string} = [];
    array[0] = 1;
    array[2] = 3;
    array.length = 5;
    array.extra = "x";
    const copy = clone(array);
    expect(Array.isArray(copy)).toBe(true);
    expect([copy.length, 1 in copy, copy[2], copy.extra]).toEqual([5, false, 3, "x"]);
    expect(Object.keys(copy)).toEqual(Object.keys(structuredClone(array)));
  });

  test("a Map is deep copied, object keys included", () => {
    const key = {k: 1};
    const copy = clone(
      new Map<unknown, unknown>([
        [key, {v: 1}],
        ["s", [1, 2]],
      ]),
    );
    expect(copy).toBeInstanceOf(Map);
    const [[copiedKey, copiedValue], [stringKey, arrayValue]] = copy;
    expect(copiedKey).not.toBe(key);
    expect([copiedKey, copiedValue, stringKey, arrayValue]).toEqual([key, {v: 1}, "s", [1, 2]]);
  });

  test("a Set is deep copied in order", () => {
    const key = {k: 1};
    const copy = clone(new Set([1, "a", key]));
    expect(copy).toBeInstanceOf(Set);
    expect(Array.from(copy)).toEqual([1, "a", key]);
    expect(copy.has(key)).toBe(false);
  });
});

describe("crStructuredClone references", () => {
  test("shared references stay shared", () => {
    const shared = {n: 1};
    const copy = clone({a: shared, b: shared});
    expect(copy.a).toBe(copy.b);
    expect(copy.a).not.toBe(shared);
  });

  test("an object cycle points back at the copy", () => {
    const root: Record<string, unknown> = {};
    root.self = root;
    root.list = [root];
    const copy = clone(root);
    expect(copy.self).toBe(copy);
    expect((copy.list as unknown[])[0]).toBe(copy);
  });

  test("a Map cycle points back at the copy", () => {
    const map = new Map<string, unknown>();
    map.set("me", map);
    const copy = clone(map);
    expect(copy.get("me")).toBe(copy);
  });

  test("a deep chain does not overflow the stack", () => {
    const head: Record<string, unknown> = {};
    let node = head;

    for (let index = 0; index < 100000; index++) {
      const next = {};
      node.next = next;
      node = next;
    }

    let copy = clone(head);
    let depth = 0;

    while (copy.next) {
      copy = copy.next as Record<string, unknown>;
      depth++;
    }

    expect(depth).toBe(100000);
  });
});

describe("installStructuredClone", () => {
  test("fills a missing global", () => {
    const globals: Record<string, unknown> = {};
    installStructuredClone(globals);
    expect(globals.structuredClone).toBe(crStructuredClone);
  });

  test("keeps an existing global", () => {
    const globals: Record<string, unknown> = {structuredClone};
    installStructuredClone(globals);
    expect(globals.structuredClone).toBe(structuredClone);
  });
});
