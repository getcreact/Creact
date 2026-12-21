import {describe, expect, test} from "bun:test";
import {createElement, memo} from "react";

import {el, installSelectorPage, mountPage, rerenderPage, styleOf, loadCss} from "./support/selector-page.js";

installSelectorPage();

describe(":not(), :is() and :where() specificity", () => {
  test(":not() counts its argument's specificity", async () => {
    loadCss(`.a:not(.x) { width: 1px; } .a.b { width: 2px; }`);
    await mountPage(el("div", {id: "el", className: "a b"}));

    expect(styleOf("el").width).toBe(2);
  });

  test(":is() takes the specificity of its strongest argument", async () => {
    loadCss(`:is(.a, #z) { height: 1px; } .a.b { height: 2px; }`);
    await mountPage(el("div", {id: "el", className: "a b"}));

    expect(styleOf("el").height).toBe(1);
  });

  test(":where() adds no specificity", async () => {
    loadCss(`:where(.a.b.c) { opacity: 0.5; } .a { opacity: 1; }`);
    await mountPage(el("div", {id: "el", className: "a b c"}));

    expect(styleOf("el").opacity).toBe(1);
  });
});

describe("ancestor :not() watches", () => {
  test("a class inside an ancestor's :not() is watched", async () => {
    loadCss(`.card:not(.open) .body { width: 1px; }`);
    const tree = (className: string) => el("div", {className}, el("div", {id: "body", className: "body"}));
    await mountPage(tree("card"));
    expect(styleOf("body").width).toBe(1);

    await rerenderPage(tree("card open"));
    expect(styleOf("body").width).toBeUndefined();
  });

  test("an attribute inside an ancestor's :not() is watched", async () => {
    loadCss(`.card:not([data-x]) .body { width: 1px; }`);
    const tree = (dataX: string | undefined) => el("div", {className: "card", "data-x": dataX}, el("div", {id: "body", className: "body"}));
    await mountPage(tree(undefined));
    expect(styleOf("body").width).toBe(1);

    await rerenderPage(tree("1"));
    expect(styleOf("body").width).toBeUndefined();
  });
});

describe(":has()", () => {
  test(":has(> .x) follows a child being added", async () => {
    loadCss(`.card:has(> .badge) { width: 1px; }`);
    const tree = (badge: boolean) => el("div", {id: "card", className: "card"}, badge ? el("div", {key: "b", className: "badge"}) : null);
    await mountPage(tree(false));
    expect(styleOf("card").width).toBeUndefined();

    await rerenderPage(tree(true));
    expect(styleOf("card").width).toBe(1);
  });

  test(":has(input:checked) follows a descendant's checked state", async () => {
    loadCss(`.row:has(input:checked) { opacity: 0.5; }`);
    const tree = (checked: boolean) => el("div", {id: "row", className: "row"}, el("div", {}, el("input", {type: "checkbox", checked})));
    await mountPage(tree(false));
    expect(styleOf("row").opacity).toBeUndefined();

    await rerenderPage(tree(true));
    expect(styleOf("row").opacity).toBe(0.5);
  });
});

describe("a sibling's class or attribute change restyles the elements that test it", () => {
  test(":has(+ .x) follows the next sibling's class both ways", async () => {
    loadCss(`.field:has(+ .error) { width: 1px; }`);
    const tree = (error: boolean) => el("div", {}, el("div", {id: "field", className: "field"}), el("div", {className: error ? "hint error" : "hint"}));
    await mountPage(tree(false));
    expect(styleOf("field").width).toBeUndefined();

    await rerenderPage(tree(true));
    expect(styleOf("field").width).toBe(1);

    await rerenderPage(tree(false));
    expect(styleOf("field").width).toBeUndefined();
  });

  test(":has(~ [attr]) follows a later sibling's attribute both ways", async () => {
    loadCss(`.field:has(~ [data-on]) { opacity: 0.5; }`);
    const tree = (on: boolean) => el("div", {}, el("div", {id: "field", className: "field"}), el("div", {className: "hint"}), el("div", on ? {"data-on": ""} : {}));
    await mountPage(tree(false));
    expect(styleOf("field").opacity).toBeUndefined();

    await rerenderPage(tree(true));
    expect(styleOf("field").opacity).toBe(0.5);

    await rerenderPage(tree(false));
    expect(styleOf("field").opacity).toBeUndefined();
  });

  test(":nth-child(n of .x) follows its siblings' classes", async () => {
    loadCss(`.row:nth-child(2 of .on) { width: 1px; }`);
    const tree = (firstOn: boolean) => el("div", {}, el("div", {className: firstOn ? "row on" : "row"}), el("div", {id: "second", className: "row on"}));
    await mountPage(tree(false));
    expect(styleOf("second").width).toBeUndefined();

    await rerenderPage(tree(true));
    expect(styleOf("second").width).toBe(1);
  });

  test(":nth-child(n of .x) restyles a sibling that did not re-render", async () => {
    loadCss(`.row:nth-child(2 of .on) { width: 1px; }`);
    const Second = memo(() => el("div", {id: "second", className: "row on"}));
    const tree = (firstOn: boolean) => el("div", {}, el("div", {className: firstOn ? "row on" : "row"}), createElement(Second));
    await mountPage(tree(false));
    expect(styleOf("second").width).toBeUndefined();

    await rerenderPage(tree(true));
    expect(styleOf("second").width).toBe(1);
  });
});
