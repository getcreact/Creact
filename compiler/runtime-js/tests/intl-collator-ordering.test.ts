import {describe, expect, test} from "bun:test";

import {CrCollator} from "../src/globals/intl/collator.js";
import {NODE_COMPARISONS, NODE_SORT_ORDER} from "./fixtures/intl-collator-node.js";

function sortWith(collator: InstanceType<typeof CrCollator>, list: readonly string[]): string[] {
  return [...list].reverse().sort((a, b) => collator.compare(a, b) || (a < b ? -1 : a > b ? 1 : 0));
}

describe("CrCollator ordering matches Node 24", () => {
  test.each(Object.entries(NODE_SORT_ORDER))("sorts like ICU for %s", (locale, sorted) => {
    expect(sortWith(new CrCollator(locale), sorted)).toEqual([...sorted]);
  });

  test.each(NODE_COMPARISONS.map(([locale, options, pairs]) => [locale, JSON.stringify(options), options, pairs] as const))(
    "compares like ICU for %s with %s",
    (locale, _optionsLabel, options, pairs) => {
      const collator = new CrCollator(locale, options);
      for (const [a, b, expected] of pairs) expect([a, b, collator.compare(a, b)]).toEqual([a, b, expected]);
    },
  );
});

describe("CrCollator ordering options", () => {
  test("numeric sorts digit runs as numbers", () => {
    const collator = new CrCollator("en", {numeric: true});

    expect(sortWith(collator, ["item 10", "item 2", "item 1", "Item 1", "item 01"])).toEqual(["item 01", "item 1", "Item 1", "item 2", "item 10"]);
  });

  test("the kn unicode extension turns on numeric ordering", () => {
    expect(new CrCollator("en-u-kn").compare("2", "10")).toBe(-1);
  });

  test("Danish sorts upper case first by default", () => {
    expect(sortWith(new CrCollator("da"), ["b", "a", "B", "A"])).toEqual(["A", "a", "B", "b"]);
  });

  test("caseFirst false overrides the Danish upper case default", () => {
    expect(sortWith(new CrCollator("da", {caseFirst: "false"}), ["b", "a", "B", "A"])).toEqual(["a", "A", "b", "B"]);
  });

  test("Russian sorts Cyrillic before Latin", () => {
    expect(sortWith(new CrCollator("ru"), ["zebra", "яблоко", "apple"])).toEqual(["яблоко", "apple", "zebra"]);
  });

  test("English sorts Cyrillic after Latin", () => {
    expect(sortWith(new CrCollator("en"), ["zebra", "яблоко", "apple"])).toEqual(["apple", "zebra", "яблоко"]);
  });
});

describe("CrCollator compare results", () => {
  const collator = new CrCollator("en");

  test("identical strings compare equal", () => {
    expect(collator.compare("abc", "abc")).toBe(0);
  });

  test("canonically equivalent strings compare equal", () => {
    expect(collator.compare("é", "é")).toBe(0);
  });

  test("a smaller string gives exactly -1", () => {
    expect(collator.compare("a", "zzz")).toBe(-1);
  });

  test("a larger string gives exactly 1", () => {
    expect(collator.compare("zzz", "a")).toBe(1);
  });
});
