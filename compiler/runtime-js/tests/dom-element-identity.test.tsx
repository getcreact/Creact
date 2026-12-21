/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {createElement} from "react";

import {CR_HANDLE} from "../src/dom/handle.js";
import {CrElement, elementForHandle} from "../src/dom/element.js";
import {getNodeRect} from "../src/native-api/geometry.js";
import {getScrollY, scrollTo as scrollHandleTo} from "../src/native-api/scroll.js";
import setFocus from "../src/native-api/focus.js";
import {$, el, installDomElementHarness, layoutRowsPage, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {ElementRef} from "./support/element-ref.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

describe("refs hold CrElement objects", () => {
  const ref = new ElementRef();

  beforeEach(async () => {
    await mount(el("div", {id: "x", ref}));
  });

  test("a ref gets a CrElement", () => {
    expect(ref.element).toBeInstanceOf(CrElement);
  });

  test("the element converts to its handle through valueOf and unary plus", () => {
    expect([ref.element.valueOf(), +ref.element]).toEqual([handleById("x"), handleById("x")]);
  });

  test("the element exposes its handle under CR_HANDLE", () => {
    expect(ref.element[CR_HANDLE]).toBe(handleById("x") as never);
  });

  test("elementForHandle returns the same element", () => {
    expect(elementForHandle(handleById("x"))).toBe(ref.element);
  });
});

describe("the handle APIs accept elements", () => {
  beforeEach(async () => {
    await mount(rowsPage());
    layoutRowsPage();
  });

  test("setFocus focuses the element's node", () => {
    setFocus($("scroller"));

    expect(native.focused).toEqual([handleById("scroller")]);
  });

  test("scrollTo and getScrollY act on the element's node", () => {
    scrollHandleTo($("scroller"), 30);

    expect(getScrollY($("scroller"))).toBe(30);
  });

  test("getNodeRect reads the element's node", () => {
    expect(getNodeRect($("scroller"))).toEqual({x: 10, y: 20, w: 200, h: 100});
  });
});

describe("tag names", () => {
  beforeEach(async () => {
    await mount(rowsPage(createElement("text", {id: "raw"}, "plain")));
  });

  test.each([
    ["scroller", "UL"],
    ["field", "INPUT"],
    ["raw", "SPAN"],
  ])("#%s has the tagName %s, from its JSX tag or else its primitive", (id, tagName) => {
    expect($(id).tagName).toBe(tagName);
  });

  test("nodeName is the upper-case and localName the lower-case tag", () => {
    expect([$("a").nodeName, $("a").localName]).toEqual(["LI", "li"]);
  });
});

describe("attributes read the props", () => {
  beforeEach(async () => {
    await mount(rowsPage());
  });

  test("id and className", () => {
    expect([$("a").id, $("a").className, $("scroller").className]).toEqual(["a", "row first", "list tall"]);
  });

  test("classList holds the class tokens", () => {
    expect($("a").classList.contains("first")).toBe(true);
    expect([...$("a").classList]).toEqual(["row", "first"]);
  });

  test("dataset holds the data props in camel case", () => {
    expect($("a").dataset).toEqual({index: "0", rowKind: "task"});
  });

  test("getAttribute reads data and class attributes by their HTML names", () => {
    expect([$("a").getAttribute("data-row-kind"), $("a").getAttribute("class")]).toEqual(["task", "row first"]);
  });

  test("hasAttribute is false for a prop that is not set", () => {
    expect($("a").hasAttribute("title")).toBe(false);
  });

  test("a button reports disabled and its type", () => {
    expect([$("btn").disabled, $("btn").type]).toEqual([true, "submit"]);
  });

  test("textContent joins the text of the subtree", () => {
    expect([$("btn").textContent, $("scroller").textContent]).toEqual(["Save", "row arow brow crow drow e"]);
  });
});

describe("type defaults", () => {
  beforeEach(async () => {
    await mount(el("div", {id: "wrap"}, el("button", {id: "plain"}), el("select", {id: "one"}), el("select", {id: "many", multiple: true})));
  });

  test.each([
    ["a button without a type", "plain", "submit"],
    ["a single select", "one", "select-one"],
    ["a multiple select", "many", "select-multiple"],
    ["a div", "wrap", ""],
  ])("%s reports type %p", (_, id, type) => {
    expect($(id).type).toBe(type);
  });
});
