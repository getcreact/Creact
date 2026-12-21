import {describe, expect, test} from "bun:test";

import {cachedFormatter} from "../src/globals/intl/formatter-cache.js";

describe("cachedFormatter", () => {
  function countedCache(limit = 8, context?: () => string) {
    const calls: unknown[][] = [];
    const formatterFor = cachedFormatter(
      limit,
      (locales, options) => {
        calls.push([locales, options]);

        return {locales, options};
      },
      context,
    );

    return {formatterFor, calls};
  }

  test("the same arguments return the same instance", () => {
    const {formatterFor, calls} = countedCache();

    expect(formatterFor("en", {style: "x"})).toBe(formatterFor("en", {style: "x"}));
    expect(calls.length).toBe(1);
  });

  test("the order of option keys does not matter", () => {
    const {formatterFor, calls} = countedCache();
    formatterFor("en", {a: 1, b: 2});
    formatterFor("en", {b: 2, a: 1});

    expect(calls.length).toBe(1);
  });

  test("a number and a string option differ", () => {
    const {formatterFor, calls} = countedCache();
    formatterFor("en", {a: 1});
    formatterFor("en", {a: "1"});

    expect(calls.length).toBe(2);
  });

  class OptionBag {
    a = 1;
  }

  test.each([
    [
      "options with a getter",
      {
        get a() {
          return 1;
        },
      },
    ],
    ["a class instance", new OptionBag()],
    ["nested options", {a: {b: 1}}],
  ])("%s are not cached", (_kind, options) => {
    const {formatterFor, calls} = countedCache();
    formatterFor("en", options);
    formatterFor("en", options);

    expect(calls.length).toBe(2);
  });

  test("a new context value misses", () => {
    let locale = "en";
    const {formatterFor, calls} = countedCache(8, () => locale);
    formatterFor(undefined, undefined);
    locale = "de";
    formatterFor(undefined, undefined);

    expect(calls.length).toBe(2);
  });

  test("the cache is cleared at the limit", () => {
    const {formatterFor, calls} = countedCache(2);
    formatterFor("en", undefined);
    formatterFor("de", undefined);
    formatterFor("fr", undefined);
    formatterFor("en", undefined);

    expect(calls.length).toBe(4);
  });

  test("a locale list and its comma-joined string do not collide", () => {
    const {formatterFor, calls} = countedCache();
    formatterFor(["en", "de"], undefined);
    formatterFor("en,de", undefined);

    expect(calls.length).toBe(2);
  });

  test("undefined and empty-string locales do not collide", () => {
    const {formatterFor, calls} = countedCache();
    formatterFor(undefined, undefined);
    formatterFor("", undefined);

    expect(calls.length).toBe(2);
  });

  test("option values containing separators do not collide", () => {
    const {formatterFor, calls} = countedCache();
    formatterFor("en", {a: "x", b: "y"});
    formatterFor("en", {a: "x;b=string:y"});

    expect(calls.length).toBe(2);
  });

  test("non-enumerable options still tell formatters apart", () => {
    const {formatterFor, calls} = countedCache();
    const hidden = Object.defineProperty({}, "style", {value: "percent", enumerable: false});
    formatterFor("en", {});
    formatterFor("en", hidden);

    expect(calls.length).toBe(2);
  });
});
