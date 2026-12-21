import path from "node:path";

import {describe, expect, test} from "bun:test";

import {hasUaDefault} from "../src/cascade/ua-defaults";
import {extract, stylesOf} from "./support/extract";

interface CrUaStyles {
  uaStyleTable(): Record<string, Record<string, unknown>>;
}

const {uaStyleTable} = (await import(path.resolve(import.meta.dir, "../../runtime-js/src/reconciler/style/ua-styles.ts"))) as CrUaStyles;

function tagEntry(tag: string, when: Record<string, unknown> = {}): Record<string, unknown> {
  return {_target: "*", _when: {is: {tag, ...when}}};
}

function borderKeys(entry: Record<string, unknown> | undefined): string[] {
  return Object.keys(entry ?? {}).filter((key) => key.startsWith("border"));
}

describe("resets of UA default props on type selectors", () => {
  test("a type selector's reset of a UA prop reaches the table", () => {
    expect(stylesOf(`button { background-color: initial; }`)["&button"]).toEqual({...tagEntry("button"), backgroundColor: null});
  });

  test("a shorthand reset keeps every longhand the UA sheet may set", () => {
    expect(stylesOf(`h1 { margin: unset; }`)["&h1"]).toEqual({
      ...tagEntry("h1"),
      marginTop: null,
      marginRight: null,
      marginBottom: null,
      marginLeft: null,
      marginX: null,
      marginY: null,
    });
  });

  test("a reset that shadows an earlier value of the same selector is still emitted", () => {
    expect(stylesOf(`button { color: red; } button { color: initial; }`)["&button"]).toEqual({...tagEntry("button"), color: null});
  });

  test("a selector that starts with a class keeps the reset", () => {
    expect(stylesOf(`.card button { background-color: initial; }`)[".card button"]).toEqual({
      backgroundColor: null,
      _target: "*",
      _when: {is: {tag: "button"}, up: [{classes: ["card"]}]},
    });
    expect(stylesOf(`.toolbar > h1 { margin-top: unset; }`)[".toolbar > h1"]).toEqual({
      marginTop: null,
      _target: "*",
      _when: {is: {tag: "h1"}, up: [{classes: ["toolbar"], child: true}]},
    });
  });

  test("a state on a type selector keeps the reset", () => {
    expect(stylesOf(`a:hover { color: unset; }`)["&a:hover"]).toEqual({color: null, _target: "*:hover", _when: {is: {tag: "a"}}});
  });

  test.each(["revert", "revert-layer"])("%s rolls back to the UA default, so nothing is emitted", (keyword) => {
    expect(stylesOf(`button { background-color: ${keyword}; }`)["&button"]).not.toHaveProperty("backgroundColor");
    expect(borderKeys(stylesOf(`button { border: ${keyword}; }`)["&button"])).toEqual([]);
  });

  test.each(["revert", "revert-layer"])("%s over an earlier value of the same selector leaves the UA default", (keyword) => {
    expect(stylesOf(`button { color: red; } button { color: ${keyword}; }`)["&button"]).not.toHaveProperty("color");
  });

  test("a reset of a prop the UA sheet never sets is pruned", () => {
    expect(stylesOf(`button { letter-spacing: initial; }`)["&button"]).not.toHaveProperty("letterSpacing");
  });

  test("a reset inside @media lands in that media bucket", () => {
    const {styles, mq} = extract(`@media (min-width: 600px) { h1 { margin-top: initial; } }`);

    expect(styles).toEqual({});
    expect(mq["(min-width: 600px)"]?.["&h1"]).toEqual({...tagEntry("h1"), marginTop: null});
  });

  test("a reset inside @starting-style is not kept", () => {
    expect(JSON.stringify(stylesOf(`@starting-style { button { opacity: initial; } }`))).not.toContain("opacity");
  });
});

describe("resets of UA default props on plain classes", () => {
  test.each([
    [`.btn { background-color: initial; }`, "btn", {backgroundColor: null}],
    [`.nav-link { color: inherit; }`, "nav-link", {color: null}],
    [`.btn:hover { background-color: unset; }`, "btn:hover", {backgroundColor: null}],
    [`.gap { margin-top: unset; }`, "gap", {marginTop: null}],
  ])("%s is kept: the element may be a tag the UA sheet styles", (css, key, reset) => {
    expect(stylesOf(css)[key]).toEqual(reset);
  });

  test.each([`.btn { letter-spacing: initial; }`, `.btn { letter-spacing: inherit; }`, `.btn { z-index: initial; }`])("%s is pruned: the UA sheet never sets the prop", (css) => {
    expect(stylesOf(css).btn).toEqual({});
  });

  test("revert on a plain class leaves the UA default", () => {
    expect(stylesOf(`.btn { background-color: revert; }`).btn).toEqual({});
  });
});

describe("the compiler's list of UA props", () => {
  test("covers every prop the runtime's UA sheet sets", () => {
    const props = Object.values(uaStyleTable()).flatMap((entry) => Object.keys(entry).filter((prop) => !prop.startsWith("_")));

    expect(props.length).toBeGreaterThan(0);
    expect(props.filter((prop) => !hasUaDefault(prop))).toEqual([]);
  });
});
