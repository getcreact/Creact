import {describe, expect, test} from "bun:test";

import {domDefaultCounter, preventDefaultOn} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo} from "./support/web-input-harness.js";

installStubWindowPerTest();

async function focusedField(props: Record<string, unknown> = {value: ""}) {
  const h = await makeHarness();
  const field = h.create("textinput", props);
  h.mousedown(field);
  h.events.length = 0;

  return {h, field, el: h.el(field)};
}

async function fieldWithSelection() {
  const {h, field, el} = await focusedField();
  el.value = "hello world";
  el.selectionStart = 6;
  el.selectionEnd = 11;

  return {h, field, el};
}

describe("web host native editing", () => {
  test("the DOM input inserts typed text itself", async () => {
    const {h, el} = await focusedField();
    const dom = domDefaultCounter();

    h.stage.fire("beforeinput", {target: el, data: "a", inputType: "insertText", ...dom});

    expect(dom.count).toBe(0);
  });

  test("a prevented textInput keeps the DOM input from inserting", async () => {
    const {h, el} = await focusedField();
    preventDefaultOn(h, "textInput");
    const dom = domDefaultCounter();

    h.stage.fire("beforeinput", {target: el, data: "a", inputType: "insertText", ...dom});

    expect(dom.count).toBe(1);
  });

  test("deletions are left to the DOM input", async () => {
    const {h, el} = await focusedField();
    const dom = domDefaultCounter();

    h.stage.fire("beforeinput", {target: el, data: null, inputType: "deleteContentBackward", ...dom});

    expect(dom.count).toBe(0);
    expect(h.events).toEqual([]);
  });

  test("an edit reports change with the whole value and the selection, newlines kept", async () => {
    const {h, field, el} = await focusedField();
    el.value = "a\nb";
    el.selectionStart = 3;
    el.selectionEnd = 3;

    h.stage.fire("input", {target: el});

    expect(h.events).toEqual([{handle: field, event: {type: "change", value: "a\nb", selectionStart: 3, selectionEnd: 3, path: pathTo(h, field)}}]);
  });

  test("a moved selection reports select once", async () => {
    const {h, field, el} = await focusedField();
    el.value = "hello";
    el.selectionStart = 1;
    el.selectionEnd = 4;

    h.win.doc.fire("selectionchange", {});
    h.win.doc.fire("selectionchange", {});

    expect(h.events).toEqual([{handle: field, event: {type: "select", selectionStart: 1, selectionEnd: 4, path: pathTo(h, field)}}]);
  });
});

describe("web host value updates", () => {
  async function focusedFieldSelecting() {
    const {h, field, el} = await focusedField({value: "hello"});
    h.win.doc.activeElement = el;
    el.selectionStart = 1;
    el.selectionEnd = 3;

    return {h, field, el};
  }

  test("a longer value keeps the focused field's selection", async () => {
    const {h, field, el} = await focusedFieldSelecting();

    h.engine.setProps(field, JSON.stringify({value: "hello world"}));

    expect([el.value, el.selectionStart, el.selectionEnd]).toEqual(["hello world", 1, 3]);
  });

  test("a shorter value clamps the focused field's selection to its length", async () => {
    const {h, field, el} = await focusedFieldSelecting();

    h.engine.setProps(field, JSON.stringify({value: "hi"}));

    expect([el.value, el.selectionStart, el.selectionEnd]).toEqual(["hi", 1, 2]);
  });

  test("a new value leaves the selection of a field without focus alone", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {value: "hello"});
    const el = h.el(field);
    el.selectionStart = 1;
    el.selectionEnd = 3;

    h.engine.setProps(field, JSON.stringify({value: "hi"}));

    expect([el.value, el.selectionStart, el.selectionEnd]).toEqual(["hi", 1, 3]);
  });
});

describe("web host textinput element", () => {
  test("secure renders a password input", async () => {
    const h = await makeHarness();
    const secure = h.create("textinput", {secure: true});

    expect(h.el(secure).getAttribute("type")).toBe("password");
  });

  test("multiline renders a textarea without a type", async () => {
    const h = await makeHarness();
    const multi = h.create("textinput", {multiline: true});

    expect(h.el(multi).tagName.toLowerCase()).toBe("textarea");
    expect(h.el(multi).getAttribute("type")).toBeNull();
  });

  test("selectionColor becomes a CSS variable", async () => {
    const h = await makeHarness();
    const tinted = h.create("textinput", {selectionColor: "#ff000066"});

    expect((h.el(tinted).style as unknown as {props: Record<string, string>}).props["--cr-selection-color"]).toBe("#ff000066");
  });
});

describe("web host clipboard", () => {
  test("copy and cut carry the selected text, paste the clipboard text", async () => {
    const {h, field, el} = await fieldWithSelection();

    h.stage.fire("copy", {target: el});
    h.stage.fire("cut", {target: el});
    h.stage.fire("paste", {target: el, clipboardData: {getData: () => "pasted"}});

    const path = pathTo(h, field);
    expect(h.events).toEqual([
      {handle: field, event: {type: "copy", text: "world", path}},
      {handle: field, event: {type: "cut", text: "world", path}},
      {handle: field, event: {type: "paste", text: "pasted", path}},
    ]);
  });

  test("a prevented paste prevents the DOM paste", async () => {
    const {h, el} = await fieldWithSelection();
    preventDefaultOn(h, "paste");
    const dom = domDefaultCounter();

    h.stage.fire("paste", {target: el, clipboardData: {getData: () => "x"}, ...dom});

    expect(dom.count).toBe(1);
  });
});
