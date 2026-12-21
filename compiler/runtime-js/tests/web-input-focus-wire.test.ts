import {describe, expect, test} from "bun:test";

import {WebNative} from "../src/web/native.js";
import {domDefaultCounter, firstSent, preventDefaultOn} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo, sentOf, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

async function fieldThenButtonIcon() {
  const h = await makeHarness();
  const field = h.create("textinput", {});
  const button = h.create("box", {role: "button"});
  const icon = h.child(button, "box", {});
  h.mousedown(field);
  h.events.length = 0;

  return {h, field, button, icon};
}

describe("web host pointer focus", () => {
  test("mousedown focuses the nearest focusable ancestor", async () => {
    const {h, button, icon} = await fieldThenButtonIcon();

    h.mousedown(icon);

    expect(h.input.focusedNode()?.handle).toBe(button);
  });

  test("the blur and focus say pointer and name each other as relatedTarget", async () => {
    const {h, field, button, icon} = await fieldThenButtonIcon();

    h.mousedown(icon);

    expect(sentOf(h, "blur")).toEqual([{handle: field, event: {type: "blur", cause: "pointer", relatedTarget: button, path: pathTo(h, field)}}]);
    expect(sentOf(h, "focus")).toEqual([{handle: button, event: {type: "focus", cause: "pointer", relatedTarget: field, path: pathTo(h, button)}}]);
  });

  test("focusing a role=button box neither moves DOM focus nor scrolls it into view", async () => {
    const {h, button, icon} = await fieldThenButtonIcon();

    h.mousedown(icon);

    expect(h.win.doc.activeElement).toBeNull();
    expect(h.el(button).scrolledIntoView).toEqual([]);
  });

  test("tabIndex makes a box focusable and DOM-focused", async () => {
    const h = await makeHarness();
    const tabbable = h.create("box", {tabIndex: -1});

    h.mousedown(tabbable);

    expect(h.input.focusedNode()?.handle).toBe(tabbable);
    expect(h.win.doc.activeElement).toBe(h.el(tabbable));
  });

  test("href makes a box focusable", async () => {
    const h = await makeHarness();
    const link = h.create("box", {href: "/x"});

    h.mousedown(link);

    expect(h.input.focusedNode()?.handle).toBe(link);
  });

  test("pressing a plain box clears focus with a blur to nothing", async () => {
    const h = await makeHarness();
    const link = h.create("box", {href: "/x"});
    const plain = h.create("box", {});
    h.mousedown(link);
    h.events.length = 0;

    h.mousedown(plain);

    expect(h.input.focusedNode()).toBeNull();
    expect(sentOf(h, "blur")[0]).toMatchObject({handle: link, event: {relatedTarget: 0}});
    expect(sentOf(h, "focus")).toEqual([]);
  });

  test("a prevented pointerDown does not move focus or let the DOM move it", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {});
    const other = h.create("textinput", {});
    h.mousedown(field);
    preventDefaultOn(h, "pointerDown");
    h.events.length = 0;
    const dom = domDefaultCounter();

    h.mousedown(other, {...dom});

    expect(h.input.focusedNode()?.handle).toBe(field);
    expect(sentOf(h, "blur")).toEqual([]);
    expect(dom.count).toBe(1);
  });
});

describe("web host programmatic and browser focus", () => {
  test("programmatic focus says so and scrolls the node into view", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {});
    h.events.length = 0;

    h.input.focusHandle(field);

    expect(firstSent(h, "focus")).toMatchObject({cause: "programmatic", relatedTarget: 0});
    expect(h.el(field).scrolledIntoView).toEqual([{block: "nearest", inline: "nearest"}]);
  });

  test("focus the browser moves itself is keyboard focus with blur and focus", async () => {
    const h = await makeHarness();
    const first = h.create("textinput", {});
    const second = h.create("textinput", {});
    h.input.focusHandle(first);
    h.events.length = 0;

    h.win.doc.activeElement = h.el(second);
    h.stage.fire("focusin", {target: h.el(second)});

    expect(sentOf(h, "blur")).toMatchObject([{handle: first, event: {cause: "keyboard", relatedTarget: second}}]);
    expect(sentOf(h, "focus")).toMatchObject([{handle: second, event: {cause: "keyboard", relatedTarget: first}}]);
  });

  test("keys go to the node the browser moved focus to", async () => {
    const h = await makeHarness();
    const first = h.create("textinput", {});
    const second = h.create("textinput", {});
    h.mousedown(first);
    h.win.doc.activeElement = h.el(second);
    h.stage.fire("focusin", {target: h.el(second)});
    h.events.length = 0;

    h.keydown({key: "b", code: "KeyB"});
    h.stage.fire("beforeinput", {target: h.el(second), data: "b", inputType: "insertText"});

    expect(typesOf(h, second)).toEqual(["keyDown", "textInput"]);
    expect(typesOf(h, first)).toEqual([]);
  });
});

describe("web host focused prop", () => {
  test("focused: true focuses the node and the DOM element", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {value: ""});
    h.events.length = 0;

    h.engine.setProps(field, JSON.stringify({focused: true}));

    expect(typesOf(h, field)).toEqual(["focus"]);
    expect(h.win.doc.activeElement).toBe(h.el(field));
  });

  test("focused: true routes keys to that node", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {value: ""});
    h.engine.setProps(field, JSON.stringify({focused: true}));
    h.events.length = 0;

    h.keydown({key: "x", code: "KeyX"});

    expect(typesOf(h, field)).toContain("keyDown");
  });

  test("focused: false blurs the node and stops routing keys to it", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {value: ""});
    h.engine.setProps(field, JSON.stringify({focused: true}));
    h.events.length = 0;

    h.engine.setProps(field, JSON.stringify({focused: false}));
    h.keydown({key: "x", code: "KeyX"});

    expect(typesOf(h, field)).toEqual(["blur"]);
  });

  test("setFocus through the native shim routes keys to the node", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {value: ""});
    const native = new WebNative({engine: h.engine, input: h.input, getScale: () => 1});
    h.events.length = 0;

    native.setFocus(field);
    h.keydown({key: "x", code: "KeyX"});

    expect(typesOf(h, field)).toContain("keyDown");
  });
});
