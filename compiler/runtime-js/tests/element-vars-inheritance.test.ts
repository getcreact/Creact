import {describe, expect, test} from "bun:test";

import {card, installElementVarsPage, propsOf} from "./support/element-vars-table.js";
import {box, renderTree} from "./support/style-table-page.js";

installElementVarsPage();

describe("custom properties inherited through the reconciler tree", () => {
  test("an ancestor class's variable reaches a descendant created before it was appended", async () => {
    await renderTree(box({className: "dark"}, box({}, card())));

    expect(propsOf("card").backgroundColor).toBe("#000000");
  });

  test("the global value applies without the ancestor", async () => {
    await renderTree(box({}, card()));

    expect(propsOf("card").backgroundColor).toBe("#ffffff");
  });

  test("the nearest ancestor wins", async () => {
    await renderTree(box({className: "dark"}, box({className: "alt"}, card())));

    expect(propsOf("card").backgroundColor).toBe("#333333");
  });

  test("a variable declared by another class on the same element applies", async () => {
    await renderTree(box({id: "a", className: "theme text"}));

    expect(propsOf("a").color).toBe("#ff0000");
  });

  test("a var() fallback applies when no class declares the variable", async () => {
    await renderTree(box({id: "b", className: "text"}));

    expect(propsOf("b").color).toBe("#00ff00");
  });

  test("a variable from an ancestor-selector rule reaches deeper descendants", async () => {
    await renderTree(box({className: "dark"}, box({className: "panel"}, card())));

    expect(propsOf("card").backgroundColor).toBe("#222222");
  });

  test("a shorthand reading an inherited variable is split into longhands", async () => {
    await renderTree(box({className: "s4"}, box({id: "pad", className: "pad"})));

    expect(propsOf("pad")).toMatchObject({paddingTop: 4, paddingRight: 8, paddingBottom: 4, paddingLeft: 8});
    expect(propsOf("pad").padding).toBeUndefined();
  });

  test("a flex shorthand whose variable is a lone basis grows and shrinks by one", async () => {
    await renderTree(box({className: "s4"}, box({id: "grow", className: "grow"})));

    expect(propsOf("grow")).toMatchObject({flexGrow: 1, flexShrink: 1, flexBasis: 4});
  });

  test("a non-inherited variable skips the descendants", async () => {
    await renderTree(box({className: "local"}, box({id: "child", className: "wide"})));

    expect(propsOf("child").borderTopWidth).toBe(3);
  });

  test("a non-inherited variable applies on its own element", async () => {
    await renderTree(box({id: "self", className: "local wide"}));

    expect(propsOf("self").borderTopWidth).toBe(1);
  });

  test("custom property keys are never sent to the host", async () => {
    await renderTree(box({id: "dark", className: "dark"}, card()));

    expect(Object.keys(propsOf("dark"))).toEqual(["id"]);
  });

  test("an important shorthand read from a variable still overrides inline longhands", async () => {
    await renderTree(box({className: "dark"}, box({id: "paint", className: "paint", style: {backgroundImage: "linear-gradient(red, blue)"}})));

    expect(propsOf("paint").backgroundColor).toBe("#000000");
    expect(propsOf("paint").backgroundImage).toBeUndefined();
  });
});
