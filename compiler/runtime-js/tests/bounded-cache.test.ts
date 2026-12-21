import {describe, expect, test} from "bun:test";

import {CrBoundedCache} from "../src/reconciler/bounded-cache.js";

function upperCaseLoader(cache: CrBoundedCache<string>) {
  const calls: string[] = [];
  const load = (key: string) =>
    cache.getOrCreate(key, () => {
      calls.push(key);

      return key.toUpperCase();
    });

  return {calls, load};
}

describe("CrBoundedCache", () => {
  test("creates once per key", () => {
    const {calls, load} = upperCaseLoader(new CrBoundedCache(4));
    load("a");
    load("a");

    expect(calls).toEqual(["a"]);
  });

  test("returns the cached value on a hit", () => {
    const {load} = upperCaseLoader(new CrBoundedCache(4));
    load("a");

    expect(load("a")).toBe("A");
  });

  test("caches null values", () => {
    const cache = new CrBoundedCache<string | null>(4);
    let calls = 0;
    const create = () => {
      calls++;

      return null;
    };

    expect(cache.getOrCreate("a", create)).toBeNull();
    expect(cache.getOrCreate("a", create)).toBeNull();
    expect(calls).toBe(1);
  });

  test("drops every entry when an insert would exceed the limit", () => {
    const {calls, load} = upperCaseLoader(new CrBoundedCache(2));
    for (const key of ["a", "b", "c", "c", "a"]) load(key);

    expect(calls).toEqual(["a", "b", "c", "a"]);
  });

  test("clear forgets cached values", () => {
    const cache = new CrBoundedCache<string>(4);
    const {calls, load} = upperCaseLoader(cache);
    load("a");
    cache.clear();
    load("a");

    expect(calls).toEqual(["a", "a"]);
  });

  test("passes the key to the create function", () => {
    const cache = new CrBoundedCache<string>(4);

    expect(cache.getOrCreate("ab", (key) => key.toUpperCase())).toBe("AB");
  });

  test("get misses a key that was never stored", () => {
    expect(new CrBoundedCache<number>(2).get("a")).toBeUndefined();
  });

  test("remember returns the value it stores", () => {
    expect(new CrBoundedCache<number>(2).remember("a", 1)).toBe(1);
  });

  test("get returns a remembered value", () => {
    const cache = new CrBoundedCache<number>(2);
    cache.remember("a", 1);

    expect(cache.get("a")).toBe(1);
  });

  test("remember drops every entry when it would exceed the limit", () => {
    const cache = new CrBoundedCache<number>(2);
    cache.remember("a", 1);
    cache.remember("b", 2);
    cache.remember("c", 3);

    expect([cache.get("a"), cache.get("c")]).toEqual([undefined, 3]);
  });
});
