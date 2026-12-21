import {describe, expect, test} from "bun:test";

import {el, installSelectorPage, mountPage, rootProps, setViewport, styleOf, loadCss} from "./support/selector-page.js";

installSelectorPage();

describe("the default stylesheet", () => {
  test("headings get the browser's size, weight and margin", async () => {
    loadCss("");
    await mountPage(el("h1", {id: "h1"}, "Title"));

    expect(styleOf("h1")).toMatchObject({fontSize: "200%", fontWeight: 700, marginTop: 21.44});
  });

  test("strong, em and code get their inline defaults", async () => {
    loadCss("");
    await mountPage(el("div", {}, el("strong", {id: "strong"}, "b"), el("em", {id: "em"}, "i"), el("code", {id: "code"}, "c")));

    expect(styleOf("strong").fontWeight).toBe(700);
    expect(styleOf("em").fontStyle).toBe("italic");
    expect(styleOf("code").fontFamily).toBe("monospace");
  });

  test("the HTML tag never reaches the engine", async () => {
    loadCss("");
    await mountPage(el("h1", {id: "h"}, "x"));

    expect(styleOf("h").__crTag).toBeUndefined();
  });

  test("a :where() author rule beats the defaults for its property only", async () => {
    loadCss(`:where(.t) { font-size: 14px; }`);
    await mountPage(el("h1", {id: "a", className: "t"}, "x"));

    expect(styleOf("a").fontSize).toBe(14);
    expect(styleOf("a").fontWeight).toBe(700);
  });

  test("an inherit reset removes the default for that property only", async () => {
    loadCss(`h2 { font-weight: inherit; }`);
    await mountPage(el("h2", {id: "b"}, "y"));

    expect(styleOf("b").fontWeight).toBeUndefined();
    expect(styleOf("b").fontSize).toBe("150%");
  });

  test("links with an href are blue and underlined", async () => {
    loadCss("");
    await mountPage(el("a", {id: "link", href: "/x"}));

    expect(styleOf("link")).toMatchObject({color: "#0000ee", textDecorationLine: "underline"});
  });

  test("links without an href keep the inherited color", async () => {
    loadCss("");
    await mountPage(el("a", {id: "plain"}));

    expect(styleOf("plain").color).toBeUndefined();
  });
});

describe("author type selectors", () => {
  test("a type selector styles elements with that tag", async () => {
    loadCss(`button { cursor: pointer; }`);
    await mountPage(el("button", {id: "btn"}));

    expect(styleOf("btn").cursor).toBe("pointer");
  });

  test("a type selector skips elements with another tag", async () => {
    loadCss(`button { cursor: pointer; }`);
    await mountPage(el("div", {id: "div"}));

    expect(styleOf("div").cursor).toBeUndefined();
  });

  test("a type selector styles a text input", async () => {
    loadCss(`input { padding: 4px; }`);
    await mountPage(el("input", {id: "in"}));

    expect(styleOf("in").paddingLeft ?? styleOf("in").paddingX ?? styleOf("in").padding).toBe(4);
  });
});

describe("global selectors", () => {
  test("* declarations reach every element", async () => {
    loadCss(`* { box-sizing: border-box; opacity: 0.5; }`);
    await mountPage(el("div", {id: "a"}));

    expect(styleOf("a")).toMatchObject({boxSizing: "border-box", opacity: 0.5});
  });

  test("* declarations lose to any class rule", async () => {
    loadCss(`* { opacity: 0.5; } .o { opacity: 1; }`);
    await mountPage(el("div", {id: "b", className: "o"}));

    expect(styleOf("b").opacity).toBe(1);
  });

  test("html and body declarations style the root container, body winning", async () => {
    loadCss(`html { color: #111111; font-family: Inter; } body { color: #222222; background: #ffffff; }`);
    await mountPage(el("div", {id: "a"}));

    expect(rootProps()).toMatchObject({
      color: "#222222",
      fontFamily: "Inter",
      backgroundColor: "#ffffff",
      width: "100%",
    });
  });

  test("a body rule under a media query follows live color-scheme changes", async () => {
    loadCss(`body { background: #ffffff; } @media (prefers-color-scheme: dark) { body { background: #000000; } }`);
    await mountPage(el("div", {id: "a"}));
    expect(rootProps().backgroundColor).toBe("#ffffff");

    setViewport({width: 1280, height: 720, colorScheme: "dark"});

    expect(rootProps().backgroundColor).toBe("#000000");
  });

  test(":root as an ancestor matches every element", async () => {
    loadCss(`:root .w { width: 7px; }`);
    await mountPage(el("div", {}, el("div", {id: "w", className: "w"})));

    expect(styleOf("w").width).toBe(7);
  });

  test("html > body > matches only the top-level elements", async () => {
    loadCss(`html > body > .top { height: 3px; }`);
    await mountPage(el("div", {id: "top", className: "top"}, el("div", {id: "nested", className: "top"})));

    expect(styleOf("top").height).toBe(3);
    expect(styleOf("nested").height).toBeUndefined();
  });
});
