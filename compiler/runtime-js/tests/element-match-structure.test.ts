import {describe, expect, test} from "bun:test";

import "../src/reconciler/on-demand/controls.js";
import "../src/reconciler/on-demand/details.js";
import "../src/reconciler/on-demand/dialog.js";
import "../src/reconciler/on-demand/meters.js";
import "../src/reconciler/on-demand/select.js";
import "../src/reconciler/on-demand/tooltips.js";
import {contextMatches} from "../src/reconciler/style/element-match.js";
import {el, listRows, matchingIndexes, nth, on, pseudo, text, withClass} from "./support/match-nodes.js";

function rowsBetweenText() {
  const rows = [el("li"), el("li"), el("li")];
  const [first, second, third] = rows;
  if (!first || !second || !third) throw new Error("expected three rows");
  el("ul", {}, [text("a"), first, text(" "), second, third, text("z")]);

  return rows;
}

function mixedTags() {
  const kids = [el("h2"), el("p"), el("p"), el("span")];
  el("div", {}, kids);

  return kids;
}

describe("child position pseudo-classes", () => {
  test(":first-child skips text siblings", () => {
    expect(matchingIndexes(rowsBetweenText(), pseudo("first-child"))).toEqual([0]);
  });

  test(":last-child skips text siblings", () => {
    expect(matchingIndexes(rowsBetweenText(), pseudo("last-child"))).toEqual([2]);
  });

  test(":only-child skips rows with element siblings", () => {
    expect(matchingIndexes(rowsBetweenText(), pseudo("only-child"))).toEqual([]);
  });

  test(":only-child matches a row whose only siblings are text", () => {
    const only = el("li");
    el("ul", {}, [text("x"), only]);

    expect(contextMatches(pseudo("only-child"), only)).toBe(true);
  });

  test("a node without a parent has no position", () => {
    const lone = el("li");

    expect(contextMatches(pseudo("first-child"), lone)).toBe(false);
    expect(contextMatches(nth("child", 0, 1), lone)).toBe(false);
  });
});

describe("type position pseudo-classes", () => {
  test.each([
    ["first-of-type", [0, 1, 3]],
    ["last-of-type", [0, 2, 3]],
    ["only-of-type", [0, 3]],
  ] as const)(":%s counts only siblings with the same tag", (name, expected) => {
    expect(matchingIndexes(mixedTags(), pseudo(name))).toEqual([...expected]);
  });
});

describe("nth pseudo-classes", () => {
  test.each([
    ["child", 2, 1, [0, 2, 4, 6]],
    ["child", 0, 3, [2]],
    ["child", -1, 3, [0, 1, 2]],
    ["child", -1, 0, []],
    ["last-child", 0, 1, [6]],
    ["last-child", -1, 2, [5, 6]],
  ] as const)(":nth-%s(%dn+%d) of seven rows picks %p", (kind, a, b, expected) => {
    expect(matchingIndexes(listRows(7), nth(kind, a, b))).toEqual([...expected]);
  });

  test(":nth-of-type counts same-tag siblings", () => {
    const kids = [el("p"), el("span"), el("p"), el("p")];
    el("div", {}, kids);

    expect(matchingIndexes(kids, nth("of-type", 0, 2))).toEqual([2]);
  });

  test(":nth-last-of-type counts same-tag siblings from the end", () => {
    const kids = [el("p"), el("span"), el("p"), el("p")];
    el("div", {}, kids);

    expect(matchingIndexes(kids, nth("last-of-type", 0, 1))).toEqual([1, 3]);
  });

  test("nth-child(2 of .x) counts only the siblings matching the selector", () => {
    const rows = listRows(5, (i) => ({className: i % 2 === 0 ? "x" : "y"}));

    expect(matchingIndexes(rows, nth("child", 0, 2, [withClass("x")]))).toEqual([2]);
  });

  test("nth-last-child(1 of .x) counts the matching siblings from the end", () => {
    const rows = listRows(5, (i) => ({className: i % 2 === 0 ? "x" : "y"}));

    expect(matchingIndexes(rows, nth("last-child", 0, 1, [withClass("x")]))).toEqual([4]);
  });

  test("nth-child(1 of .z) matches nothing when no sibling matches the selector", () => {
    const rows = listRows(5, (i) => ({className: i % 2 === 0 ? "x" : "y"}));

    expect(matchingIndexes(rows, nth("child", 0, 1, [withClass("z")]))).toEqual([]);
  });
});

describe("long lists", () => {
  test("a 1000-row list gives the same structural matches", () => {
    const rows = listRows(1000);

    expect(matchingIndexes(rows, pseudo("first-child"))).toEqual([0]);
    expect(matchingIndexes(rows, pseudo("last-child"))).toEqual([999]);
    expect(matchingIndexes(rows, nth("child", 2, 1))).toHaveLength(500);
    expect(matchingIndexes(rows, nth("child", -1, 3))).toEqual([0, 1, 2]);
    expect(matchingIndexes(rows, nth("last-child", -1, 2))).toEqual([998, 999]);
  });

  test("matching every row of a long list reads each sibling a bounded number of times", () => {
    const rows = Array.from({length: 2000}, () => el("li"));
    let reads = 0;
    const counted = new Proxy(rows, {
      get(target, key, receiver) {
        if (typeof key === "string" && /^\d+$/.test(key)) reads++;

        return Reflect.get(target, key, receiver);
      },
    });
    el("ul", {}, counted);
    reads = 0;

    expect(matchingIndexes(rows, nth("child", 2, 1))).toHaveLength(1000);
    expect(matchingIndexes(rows, nth("last-child", 0, 1))).toEqual([1999]);
    expect(matchingIndexes(rows, nth("of-type", 0, 2))).toEqual([1]);
    expect(matchingIndexes(rows, pseudo("last-of-type"))).toEqual([1999]);
    expect(matchingIndexes(rows, on({has: [{rel: "next", sel: on({tag: "li"})}]}))).toHaveLength(1999);
    expect(reads).toBeLessThanOrEqual(2 * rows.length);
  });
});

describe(":has() with sibling combinators", () => {
  function siblings() {
    const kids = [el("p"), el("span"), el("p", {className: "x"})];
    el("div", {}, kids);

    return kids;
  }

  test("+ looks at the next element sibling only", () => {
    expect(matchingIndexes(siblings(), on({has: [{rel: "next", sel: withClass("x")}]}))).toEqual([1]);
  });

  test("~ looks at any later sibling", () => {
    expect(matchingIndexes(siblings(), on({has: [{rel: "sibling", sel: withClass("x")}]}))).toEqual([0, 1]);
  });
});
