import {describe, expect, test} from "bun:test";
import {createElement} from "react";

import {el, installSelectorPage, mountPage, rerenderPage, send, styleOf, loadCss} from "./support/selector-page.js";

installSelectorPage();

function itemList(ids: readonly string[]) {
  return el("div", {}, ...ids.map((id) => el("div", {key: id, id, className: "item"})));
}

describe("structural pseudo-classes", () => {
  test(":first-child matches the first item only", async () => {
    loadCss(`.item:first-child { width: 1px; }`);
    await mountPage(itemList(["a", "b"]));

    expect(styleOf("a").width).toBe(1);
    expect(styleOf("b").width).toBeUndefined();
  });

  test(":last-child matches the last item only", async () => {
    loadCss(`.item:last-child { height: 1px; }`);
    await mountPage(itemList(["a", "b"]));

    expect(styleOf("b").height).toBe(1);
    expect(styleOf("a").height).toBeUndefined();
  });

  test(":nth-child(2n) matches the even items", async () => {
    loadCss(`.item:nth-child(2n) { opacity: 0.5; }`);
    await mountPage(itemList(["a", "b", "c"]));

    expect(styleOf("b").opacity).toBe(0.5);
    expect(styleOf("a").opacity).toBeUndefined();
  });

  test(":only-child skips an item with siblings", async () => {
    loadCss(`.item:only-child { flex-grow: 1; }`);
    await mountPage(itemList(["a", "b"]));

    expect(styleOf("a").flexGrow).toBeUndefined();
  });

  test(":only-child matches an item without siblings", async () => {
    loadCss(`.item:only-child { flex-grow: 1; }`);
    await mountPage(itemList(["a"]));

    expect(styleOf("a").flexGrow).toBe(1);
  });

  test("appending a sibling moves :last-child", async () => {
    loadCss(`.item:last-child { height: 1px; }`);
    await mountPage(itemList(["a", "b"]));
    expect(styleOf("b").height).toBe(1);

    await rerenderPage(itemList(["a", "b", "c"]));
    expect(styleOf("b").height).toBeUndefined();
    expect(styleOf("c").height).toBe(1);
  });

  test("reordering siblings recounts :nth-child", async () => {
    loadCss(`.item:nth-child(odd) { width: 1px; }`);
    await mountPage(itemList(["a", "b", "c"]));
    expect(styleOf("b").width).toBeUndefined();

    await rerenderPage(itemList(["c", "a", "b"]));
    expect(styleOf("c").width).toBe(1);
    expect(styleOf("a").width).toBeUndefined();
    expect(styleOf("b").width).toBe(1);
  });

  test("removing a sibling recounts :nth-child", async () => {
    loadCss(`.item:nth-child(odd) { width: 1px; }`);
    await mountPage(itemList(["c", "a", "b"]));

    await rerenderPage(itemList(["a", "b"]));
    expect(styleOf("a").width).toBe(1);
    expect(styleOf("b").width).toBeUndefined();
  });

  test(":nth-of-type counts only same-tag siblings", async () => {
    loadCss(`p:nth-of-type(2) { width: 2px; }`);
    await mountPage(el("div", {}, el("p", {id: "p1"}, "x"), el("div", {className: "item"}), el("p", {id: "p2"}, "y")));

    expect(styleOf("p2").width).toBe(2);
    expect(styleOf("p1").width).toBeUndefined();
  });

  test(":nth-last-child counts from the end", async () => {
    loadCss(`.item:nth-last-child(1) { height: 3px; }`);
    await mountPage(el("div", {}, el("div", {id: "d", className: "item"}), el("p", {}, "y"), el("div", {id: "e", className: "item"})));

    expect(styleOf("e").height).toBe(3);
    expect(styleOf("d").height).toBeUndefined();
  });

  test(":empty matches only an element without children", async () => {
    loadCss(`.box:empty { display: none; }`);
    await mountPage(el("div", {}, el("div", {id: "e", className: "box"}), el("div", {id: "f", className: "box"}, el("div", {}))));

    expect(styleOf("e").display).toBe("none");
    expect(styleOf("f").display).toBeUndefined();
  });

  test(":empty ignores a child component that renders nothing", async () => {
    loadCss(`.box:empty { display: none; }`);
    const Nothing = () => null;
    await mountPage(el("div", {}, el("div", {id: "e", className: "box"}, createElement(Nothing)), el("div", {id: "t", className: "box"}, "text")));

    expect(styleOf("e").display).toBe("none");
    expect(styleOf("t").display).toBeUndefined();
  });
});

describe("sibling combinators", () => {
  const siblings = () => el("div", {}, el("div", {id: "a", className: "a"}), el("div", {id: "b", className: "b"}), el("div", {id: "c", className: "c"}));

  test("+ matches the next sibling", async () => {
    loadCss(`.a + .b { width: 1px; }`);
    await mountPage(siblings());

    expect(styleOf("b").width).toBe(1);
  });

  test("~ matches a later sibling", async () => {
    loadCss(`.a ~ .c { height: 1px; }`);
    await mountPage(siblings());

    expect(styleOf("c").height).toBe(1);
  });

  test("+ follows the earlier sibling's hover state", async () => {
    loadCss(`.a:hover + .b { opacity: 0.5; }`);
    await mountPage(siblings());
    expect(styleOf("b").opacity).toBeUndefined();

    send("a", {type: "pointerEnter"});

    expect(styleOf("b").opacity).toBe(0.5);
  });
});
