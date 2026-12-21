/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {$, installDomElementHarness, mount, rowsPage} from "./support/dom-element-harness.js";

installDomElementHarness();

beforeEach(async () => {
  await mount(rowsPage());
});

describe("tree walking", () => {
  test("parentElement is the parent element", () => {
    expect($("a").parentElement).toBe($("scroller"));
  });

  test("children lists the child elements in order", () => {
    expect($("scroller").children.map((c) => c.id)).toEqual(["a", "b", "c", "d", "e"]);
    expect($("scroller").childElementCount).toBe(5);
  });

  test("firstElementChild and lastElementChild are the ends of children", () => {
    expect([$("scroller").firstElementChild, $("scroller").lastElementChild]).toEqual([$("a"), $("e")]);
  });

  test("next and previous siblings walk elements, null past the first", () => {
    expect([$("b").nextElementSibling, $("b").previousElementSibling, $("a").previousElementSibling]).toEqual([$("c"), $("a"), null]);
  });

  test("the app's top element hangs under BODY", () => {
    expect($("page").parentElement?.tagName).toBe("BODY");
  });

  test("a mounted element is connected", () => {
    expect($("a").isConnected).toBe(true);
  });
});

describe("contains", () => {
  test.each([
    ["page", "c", true],
    ["c", "c", true],
    ["c", "page", false],
  ])("#%s contains #%s: %p", (outer, inner, expected) => {
    expect($(outer).contains($(inner))).toBe(expected);
  });

  test("nothing contains null", () => {
    expect($("c").contains(null)).toBe(false);
  });
});

describe("matches", () => {
  test.each([
    ["a", "li.row.first", true],
    ["a", "ul > li:first-child", true],
    ["b", "li:nth-child(2n)", true],
    ["c", "li:nth-child(2n)", false],
    ["a", "[data-row-kind=task]", true],
    ["a", "[data-row-kind^=ta i]", true],
    ["a", ".page li", true],
    ["a", "li:not(.first)", false],
    ["b", "li:is(.first, .row)", true],
    ["b", ".first ~ li", true],
    ["c", ".first + li", false],
    ["scroller", "ul:has(> li.first)", true],
    ["btn", "button:disabled", true],
    ["field", "input:read-write", true],
  ])("#%s matches %s: %p", (id, selector, expected) => {
    expect($(id).matches(selector)).toBe(expected);
  });
});

describe("closest", () => {
  test.each([
    ["ul", "scroller"],
    [".page", "page"],
    ["li", "c"],
  ])("closest(%s) from #c finds #%s", (selector, id) => {
    expect($("c").closest(selector)).toBe($(id));
  });

  test("closest returns null when no ancestor matches", () => {
    expect($("c").closest("table")).toBeNull();
  });
});
