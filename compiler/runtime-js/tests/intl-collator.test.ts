import {describe, expect, test} from "bun:test";

import {CrCollator} from "../src/globals/intl/collator.js";

function compareGetter(): () => unknown {
  const getter = Object.getOwnPropertyDescriptor(CrCollator.prototype, "compare")?.get;
  if (!getter) throw new Error("CrCollator.prototype.compare has no getter");

  return getter;
}

describe("CrCollator compare getter", () => {
  const collator = new CrCollator("en");

  test("returns the same bound function on every read", () => {
    expect(collator.compare).toBe(collator.compare);
  });

  test("the bound function is anonymous and takes two arguments", () => {
    expect([collator.compare.name, collator.compare.length]).toEqual(["", 2]);
  });

  test("the bound function works detached as a sort comparator", () => {
    const {compare} = collator;

    expect(["b", "a", "C"].sort(compare)).toEqual(["a", "b", "C"]);
  });

  test.each([
    [undefined, "undefined"],
    [1, "1"],
    [null, "null"],
  ])("stringifies %p before comparing", (value, text) => {
    expect(collator.compare(value, text)).toBe(0);
  });

  test("rejects a foreign receiver", () => {
    expect(() => compareGetter().call({})).toThrow(TypeError);
  });
});

describe("CrCollator constructor", () => {
  test("has length 0", () => {
    expect(CrCollator.length).toBe(0);
  });

  test("reports its Intl class name", () => {
    expect(Object.prototype.toString.call(new CrCollator())).toBe("[object Intl.Collator]");
  });

  test("works without new", () => {
    const called = (CrCollator as unknown as (locale?: string) => InstanceType<typeof CrCollator>)("de");

    expect(called).toBeInstanceOf(CrCollator);
    expect(called.resolvedOptions().locale).toBe("de");
  });

  test("supportedLocalesOf drops unknown locales", () => {
    expect(CrCollator.supportedLocalesOf(["de", "xx", "en-u-kn"])).toEqual(["de", "en-u-kn"]);
  });

  test("supportedLocalesOf rejects an unknown localeMatcher", () => {
    expect(() => CrCollator.supportedLocalesOf("en", {localeMatcher: "x"})).toThrow(RangeError);
  });
});
