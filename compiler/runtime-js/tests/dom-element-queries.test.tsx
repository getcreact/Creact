/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {creactDocument} from "../src/dom/document.js";
import {CrDOMException} from "../src/globals/dom-exception.js";
import type {CrElement} from "../src/dom/element.js";
import {$, el, installDomElementHarness, mount, rowsPage} from "./support/dom-element-harness.js";
import {thrown} from "./support/thrown.js";

installDomElementHarness();

function ids(found: readonly CrElement[]): string[] {
  return found.map((item) => item.id);
}

describe("querying the rows page", () => {
  beforeEach(async () => {
    await mount(rowsPage());
  });

  describe(":scope", () => {
    test("is the element the query runs on", () => {
      expect(ids($("scroller").querySelectorAll(":scope > li"))).toEqual(["a", "b", "c", "d", "e"]);
    });

    test("does not match descendants that are not direct children", () => {
      expect($("page").querySelectorAll(":scope > li")).toEqual([]);
    });

    test("querySelector(':scope') finds nothing, since the element is not its own descendant", () => {
      expect($("page").querySelector(":scope")).toBeNull();
    });

    test("matches the element in matches() and closest()", () => {
      expect($("c").matches(":scope")).toBe(true);
      expect($("c").closest(":scope")).toBe($("c"));
    });

    test("in closest() is only the starting element", () => {
      expect($("c").closest("#page:scope")).toBeNull();
    });

    test("is the root for the document", () => {
      expect(ids(creactDocument.querySelectorAll(":scope > #page"))).toEqual(["page"]);
    });
  });

  describe("querySelector and querySelectorAll", () => {
    test("querySelector returns the first match in document order", () => {
      expect($("page").querySelector("li")).toBe($("a"));
    });

    test("querySelectorAll returns every match in document order", () => {
      expect(ids($("page").querySelectorAll("li.row"))).toEqual(["a", "b", "c", "d", "e"]);
    });

    test("a selector list matches in document order, not list order", () => {
      expect(ids($("page").querySelectorAll("#c, #a"))).toEqual(["a", "c"]);
    });

    test("querySelector returns null without a match", () => {
      expect($("page").querySelector("video")).toBeNull();
    });

    test("getElementsByClassName needs every listed class", () => {
      expect(ids($("page").getElementsByClassName("row first"))).toEqual(["a"]);
    });

    test("a pseudo-element never matches", () => {
      expect($("page").querySelector("li::before")).toBeNull();
    });
  });

  describe("invalid selectors", () => {
    test("an unknown pseudo-class names the bad selector", () => {
      expect(() => $("a").matches("li:frobnicate")).toThrow(/not a valid selector/);
    });

    test.each(["li >", "["])("%p throws a SyntaxError", (selector) => {
      expect(thrown(() => $("a").matches(selector)).name).toBe("SyntaxError");
    });
  });
});

describe("getElementsByClassName with tokens that are not CSS identifiers", () => {
  beforeEach(async () => {
    await mount(el("div", {id: "wrap"}, el("p", {id: "big", className: "2xl text:bold"})));
  });

  test.each(["2xl", "text:bold 2xl"])("%p finds the element", (classes) => {
    expect($("wrap").getElementsByClassName(classes)).toEqual([$("big")]);
  });

  test("a missing token finds nothing", () => {
    expect($("wrap").getElementsByClassName("2xl missing")).toEqual([]);
  });
});

describe("invalid selector errors", () => {
  test("an invalid selector throws a DOMException with the SyntaxError code", async () => {
    await mount(rowsPage());
    const error = thrown(() => $("a").matches("["));

    expect(error).toBeInstanceOf(CrDOMException);
    expect((error as CrDOMException).code).toBe(12);
  });
});

describe("CSS hex escapes in selectors", () => {
  beforeEach(async () => {
    await mount(el("div", {id: "wrap"}, el("p", {id: "1st", className: "a:b"}), el("p", {id: "2nd", title: "\u00e9t\u00e9"})));
  });

  test.each([
    ["an id", "#\\31 st", "1st"],
    ["a class", ".a\\3A b", "1st"],
    ["an attribute string", '[title="\\e9 t\\0000e9"]', "2nd"],
  ])("decode in %s", (_, selector, id) => {
    expect($("wrap").querySelector(selector)).toBe($(id));
  });
});
