import {describe, expect, test} from "bun:test";

import {computedStyle, computedStyleFiles, paddingLeft} from "./support/computed-style";

const RED = "#ef4444";

const GREEN = "#22c55e";

describe("cascade across classes: stylesheet order", () => {
  test("the later rule wins whatever the className order", () => {
    const css = `.early { background-color: ${GREEN}; } .late { background-color: ${RED}; }`;
    expect(computedStyle(css, "late early").backgroundColor).toBe(RED);
    expect(computedStyle(css, "early late").backgroundColor).toBe(RED);
  });

  test("a rule in a later file wins", () => {
    const files = {
      "a.css": `.x { background-color: ${RED}; }`,
      "b.css": `.y { background-color: ${GREEN}; }`,
    };
    expect(computedStyleFiles(files, "y x").backgroundColor).toBe(GREEN);
  });

  test("props without a conflict merge from every class", () => {
    const css = `.a { width: 10px; } .b { height: 20px; }`;
    expect(computedStyle(css, "b a")).toEqual({width: 10, height: 20});
  });
});

describe("cascade across classes: shorthands and longhands", () => {
  test("a shorthand in a later rule overrides an earlier class's longhand", () => {
    const css = `.long { padding-left: 24px; } .short { padding: 4px; }`;
    expect(paddingLeft(computedStyle(css, "long short"))).toBe(4);
    expect(paddingLeft(computedStyle(css, "short long"))).toBe(4);
  });

  test("a longhand in a later rule overrides an earlier class's shorthand", () => {
    const css = `.short { padding: 4px; } .long { padding-left: 24px; }`;
    expect(paddingLeft(computedStyle(css, "long short"))).toBe(24);
    expect(paddingLeft(computedStyle(css, "short long"))).toBe(24);
  });

  test("background resets an earlier class's background-image", () => {
    const css = `.img { background-image: linear-gradient(red, red); } .bg { background: ${GREEN}; }`;
    expect(computedStyle(css, "bg img")).toEqual({backgroundColor: GREEN});
  });
});

describe("cascade across classes: css-wide keywords", () => {
  test.each(["initial", "unset"])("background-color: %s clears another class's value whatever the className order", (keyword) => {
    const css = `.red { background-color: ${RED}; } .kw { background-color: ${keyword}; }`;
    expect(computedStyle(css, "red kw")).toEqual({});
    expect(computedStyle(css, "kw red")).toEqual({});
  });

  test.each(["unset", "inherit"])("color: %s drops another class's color so the parent's is inherited", (keyword) => {
    const css = `.red { color: ${RED}; } .kw { color: ${keyword}; }`;
    expect(computedStyle(css, "red kw")).toEqual({});
  });

  test("a keyword in an earlier rule loses to a later value", () => {
    const css = `.kw { background-color: initial; } .red { background-color: ${RED}; }`;
    expect(computedStyle(css, "red kw").backgroundColor).toBe(RED);
  });

  test("initial inside @media clears the value", () => {
    const css = `.a { width: 10px; } @media (min-width: 100px) { .a { width: initial; } }`;
    expect(computedStyle(css, "a").width).toBeUndefined();
    expect(computedStyle(css, "a", {viewport: {width: 50, height: 50}}).width).toBe(10);
  });

  test("initial in a variant clears the value while the state is on", () => {
    const css = `.a { width: 10px; } .a:hover { width: initial; }`;
    expect(computedStyle(css, "a", {state: {hover: true}}).width).toBeUndefined();
    expect(computedStyle(css, "a").width).toBe(10);
  });
});

describe("cascade across classes: !important", () => {
  test("!important beats a later rule of another class", () => {
    const css = `.imp { background-color: ${GREEN} !important; } .late { background-color: ${RED}; }`;
    expect(computedStyle(css, "imp late").backgroundColor).toBe(GREEN);
    expect(computedStyle(css, "late imp").backgroundColor).toBe(GREEN);
  });

  test("a later !important beats an earlier one whatever the className order", () => {
    const css = `.a { background-color: ${RED} !important; } .b { background-color: ${GREEN} !important; }`;
    expect(computedStyle(css, "b a").backgroundColor).toBe(GREEN);
  });

  test("!important in an earlier file beats a later file", () => {
    const files = {
      "a.css": `.x { background-color: ${GREEN} !important; }`,
      "b.css": `.x { background-color: ${RED}; }`,
    };
    expect(computedStyleFiles(files, "x").backgroundColor).toBe(GREEN);
  });

  test("!important beats inline style", () => {
    const css = `.imp { background-color: ${GREEN} !important; }`;
    const props = computedStyle(css, "imp", {style: {backgroundColor: RED}});
    expect(props.backgroundColor).toBe(GREEN);
  });

  test("inline style beats a normal declaration", () => {
    const css = `.a { background-color: ${RED}; }`;
    const props = computedStyle(css, "a", {style: {backgroundColor: GREEN}});
    expect(props.backgroundColor).toBe(GREEN);
  });

  test("an !important keyword removes an inline value", () => {
    const css = `.a { background-color: initial !important; }`;
    const props = computedStyle(css, "a", {style: {backgroundColor: RED}});
    expect(props.backgroundColor).toBeUndefined();
  });
});

describe("cascade across classes: variants and media", () => {
  test("a :hover rule outranks a later plain class rule", () => {
    const css = `.a:hover { color: ${GREEN}; } .b { color: ${RED}; }`;
    expect(computedStyle(css, "a b", {state: {hover: true}}).color).toBe(GREEN);
    expect(computedStyle(css, "a b").color).toBe(RED);
  });

  test("of two active variants the later rule wins", () => {
    const css = `.a:active { color: ${RED}; } .a:hover { color: ${GREEN}; }`;
    expect(computedStyle(css, "a", {state: {hover: true, active: true}}).color).toBe(GREEN);
  });

  test("a later plain rule beats an earlier @media rule of another class", () => {
    const css = `@media (min-width: 100px) { .a { color: ${RED}; } } .b { color: ${GREEN}; }`;
    expect(computedStyle(css, "b a").color).toBe(GREEN);
    expect(computedStyle(css, "a b").color).toBe(GREEN);
  });

  test("a later @media rule beats an earlier plain rule of another class", () => {
    const css = `.b { color: ${RED}; } @media (min-width: 100px) { .a { color: ${GREEN}; } }`;
    expect(computedStyle(css, "a b").color).toBe(GREEN);
  });

  test("a shorthand in @media overrides the class's own longhand", () => {
    const css = `.a { padding-left: 5px; } @media (min-width: 600px) { .a { padding: 10px; } }`;
    expect(paddingLeft(computedStyle(css, "a"))).toBe(10);
    expect(paddingLeft(computedStyle(css, "a", {viewport: {width: 300, height: 300}}))).toBe(5);
  });

  test("a hover-scoped variable re-resolves the base declaration", () => {
    const css = `.a { --c: ${RED}; color: var(--c); } .a:hover { --c: ${GREEN}; }`;
    expect(computedStyle(css, "a", {state: {hover: true}}).color).toBe(GREEN);
    expect(computedStyle(css, "a").color).toBe(RED);
  });

  test("a root variable redefined in @media re-resolves under that query", () => {
    const css = `:root { --w: 1px; } @media (min-width: 600px) { :root { --w: 2px; } } .a { width: var(--w); } .b { width: 5px; }`;
    expect(computedStyle(css, "a").width).toBe(2);
    expect(computedStyle(css, "a", {viewport: {width: 300, height: 300}}).width).toBe(1);
    expect(computedStyle(css, "a b").width).toBe(5);
  });
});
