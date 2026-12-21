import {describe, expect, test} from "bun:test";

import {el, installSelectorPage, mountPage, rerenderPage, styleOf, loadCss} from "./support/selector-page.js";

installSelectorPage();

describe("attribute selectors", () => {
  test.each([
    ["presence", "[data-a]", {"data-a": ""}],
    ["exact value", `[data-b="x"]`, {"data-b": "x"}],
    ["word in a list", `[data-c~="two"]`, {"data-c": "one two"}],
    ["language prefix", `[lang|="en"]`, {lang: "en-US"}],
    ["prefix", `[data-d^="pre"]`, {"data-d": "prefix"}],
    ["suffix", `[data-e$="end"]`, {"data-e": "the-end"}],
    ["substring", `[data-f*="mid"]`, {"data-f": "a-mid-b"}],
    ["case-insensitive value", `[data-g="OPEN" i]`, {"data-g": "open"}],
    ["boolean aria value", `[aria-selected="true"]`, {"aria-selected": true}],
  ])("%s matching applies the rule", async (_name, selector, attributes) => {
    loadCss(`${selector} { width: 1px; }`);
    await mountPage(el("div", {id: "a", ...attributes}));

    expect(styleOf("a").width).toBe(1);
  });

  test("an exact value selector skips another value", async () => {
    loadCss(`[data-b="x"] { width: 2px; }`);
    await mountPage(el("div", {id: "b", "data-b": "y"}));

    expect(styleOf("b").width).toBeUndefined();
  });

  test("an ancestor's attribute change restyles the descendants", async () => {
    loadCss(`.x { opacity: 1; } [data-state="open"] > .x { opacity: 0.5; }`);
    const tree = (state: string) => el("div", {"data-state": state}, el("div", {id: "x", className: "x"}));
    await mountPage(tree("closed"));
    expect(styleOf("x").opacity).toBe(1);

    await rerenderPage(tree("open"));
    expect(styleOf("x").opacity).toBe(0.5);
  });

  test("an id selector outranks classes", async () => {
    loadCss(`#main { width: 1px; } .a.b.c { width: 2px; }`);
    await mountPage(el("div", {id: "main", className: "a b c"}));

    expect(styleOf("main").width).toBe(1);
  });
});
