import {describe, expect, test} from "bun:test";

import {computedStyle, computedStyleIn} from "./support/computed-style";

const BLACK = "#000000";
const WHITE = "#ffffff";

const UNINHERITED_WIDTH = `
  @property --w { syntax: "<length>"; inherits: false; initial-value: 3px; }
  .set { --w: 1px; }
  .use { width: var(--w); }
`;

describe("css through the runtime: ancestor selectors", () => {
  const css = `.card { background-color: ${WHITE}; } .dark .card { background-color: ${BLACK}; }`;

  test("a descendant rule applies under the direct parent", () => {
    expect(computedStyleIn(css, ["dark", "card"]).backgroundColor).toBe(BLACK);
  });

  test("a descendant rule applies under a farther ancestor", () => {
    expect(computedStyleIn(css, ["dark", "", "card"]).backgroundColor).toBe(BLACK);
  });

  test("the plain rule applies under another ancestor", () => {
    expect(computedStyleIn(css, ["light", "card"]).backgroundColor).toBe(WHITE);
  });

  test("the plain rule applies without ancestors", () => {
    expect(computedStyle(css, "card").backgroundColor).toBe(WHITE);
  });

  test("a child combinator matches the direct parent", () => {
    expect(computedStyleIn(`.p > .c { width: 5px; }`, ["p", "c"])).toEqual({width: 5});
  });

  test("a child combinator skips a farther ancestor", () => {
    expect(computedStyleIn(`.p > .c { width: 5px; }`, ["p", "", "c"])).toEqual({});
  });

  test("an ancestor state selects the rule only while it holds", () => {
    const group = `.label { color: ${WHITE}; } .group:hover .label { color: ${BLACK}; }`;
    const hovered = {className: "group", state: {hover: true}};

    expect(computedStyleIn(group, [hovered, "label"]).color).toBe(BLACK);
    expect(computedStyleIn(group, ["group", "label"]).color).toBe(WHITE);
  });

  test.each([
    ["a dark ancestor", ["dark", "dark:w-1"], {width: 1}],
    ["dark on the element itself", ["dark dark:w-1"], {width: 1}],
    ["no dark class", ["dark:w-1"], {}],
  ])("tailwind darkMode selector with %s", (_case, chain, expected) => {
    expect(computedStyleIn(`.dark\\:w-1:where(.dark, .dark *) { width: 1px; }`, chain)).toEqual(expected);
  });
});

describe("css through the runtime: inherited custom properties", () => {
  const css = `
    :root { --bg: ${WHITE}; }
    .dark { --bg: ${BLACK}; }
    .alt { --bg: #333333; }
    .card { background-color: var(--bg); }
  `;

  test("an ancestor's variable reaches the descendant", () => {
    expect(computedStyleIn(css, ["dark", "", "card"]).backgroundColor).toBe(BLACK);
  });

  test("the nearest ancestor wins", () => {
    expect(computedStyleIn(css, ["dark", "alt", "card"]).backgroundColor).toBe("#333333");
  });

  test("the root value is the fallback", () => {
    expect(computedStyleIn(css, ["card"]).backgroundColor).toBe(WHITE);
  });

  test("a variable from another class on the same element applies", () => {
    expect(computedStyleIn(css, ["dark card"]).backgroundColor).toBe(BLACK);
  });

  test("a variable declared under an ancestor selector reaches deeper descendants", () => {
    const scoped = `${css} .dark .panel { --bg: #222222; }`;

    expect(computedStyleIn(scoped, ["dark", "panel", "card"]).backgroundColor).toBe("#222222");
    expect(computedStyleIn(scoped, ["panel", "card"]).backgroundColor).toBe(WHITE);
  });

  test("an inline custom property is inherited too", () => {
    const inline = {className: "", style: {"--bg": "#123456"}};

    expect(computedStyleIn(css, [inline, "card"]).backgroundColor).toBe("#123456");
  });

  test("a variable defined in terms of another resolves where it is declared", () => {
    const chained = `
      .theme { --accent: #ff0000; --border: var(--accent); }
      .inner { --accent: #00ff00; }
      .edge { border-color: var(--border); }
    `;

    expect(computedStyleIn(chained, ["theme", "inner", "edge"])).toEqual({
      borderTopColor: "#ff0000",
      borderRightColor: "#ff0000",
      borderBottomColor: "#ff0000",
      borderLeftColor: "#ff0000",
    });
  });

  test.each([
    ["bg-black bg-opacity-50", "rgb(0 0 0 / 0.5)"],
    ["bg-black", "rgb(0 0 0 / 1)"],
  ])("tailwind opacity modifiers compose on one element: %s", (className, backgroundColor) => {
    const tw = `
      .bg-black { --tw-bg-opacity: 1; background-color: rgb(0 0 0 / var(--tw-bg-opacity)); }
      .bg-opacity-50 { --tw-bg-opacity: 0.5; }
    `;

    expect(computedStyleIn(tw, [className]).backgroundColor).toBe(backgroundColor);
  });

  test("a variable registered with inherits: false applies on its own element", () => {
    expect(computedStyleIn(UNINHERITED_WIDTH, ["set use"]).width).toBe(1);
  });

  test("a variable registered with inherits: false does not reach children", () => {
    expect(computedStyleIn(UNINHERITED_WIDTH, ["set", "use"]).width).toBe(3);
  });

  test("a shorthand reading an element variable is split into longhands", () => {
    const split = `.s { --s: 4px; } .box { padding: var(--s) 8px; }`;

    expect(computedStyleIn(split, ["s", "box"])).toEqual({
      paddingTop: 4,
      paddingRight: 8,
      paddingBottom: 4,
      paddingLeft: 8,
    });
  });
});

describe("css through the runtime: shorthands across inline style and !important", () => {
  test("an inline shorthand replaces a class longhand", () => {
    expect(computedStyle(`.pl { padding-left: 24px; }`, "pl", {style: {padding: 4}})).toEqual({padding: 4});
  });

  test("an !important class shorthand replaces an inline longhand", () => {
    expect(computedStyle(`.p { padding: 16px !important; }`, "p", {style: {paddingLeft: 3}})).toEqual({paddingX: 16, paddingY: 16});
  });

  test("an inline longhand still overrides a class shorthand", () => {
    expect(computedStyle(`.p { padding: 16px; }`, "p", {style: {paddingLeft: 3}})).toEqual({paddingX: 16, paddingY: 16, paddingLeft: 3});
  });
});

describe("css through the runtime: nesting specificity", () => {
  test("& takes the highest specificity of the whole parent list", () => {
    const css = `.p, .q.r { & .c { width: 1px; } } .x.c { width: 2px; }`;

    expect(computedStyleIn(css, ["p", "x c"]).width).toBe(1);
  });
});
