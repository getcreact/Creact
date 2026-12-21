import {describe, expect, test} from "bun:test";

import {firstSent} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo, sentOf, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

async function focusedField() {
  const h = await makeHarness();
  const field = h.create("textinput", {value: ""});
  h.mousedown(field);
  h.events.length = 0;

  return {h, field, target: h.el(field)};
}

describe("web host text input", () => {
  test("a focused textinput receives textInput from beforeinput exactly once", async () => {
    const {h, field} = await focusedField();

    h.keydown({key: "a", code: "KeyA"});
    h.stage.fire("beforeinput", {data: "a", inputType: "insertText"});

    expect(typesOf(h, field)).toEqual(["keyDown", "textInput"]);
    expect(firstSent(h, "textInput").text).toBe("a");
  });

  test("a non-textinput focus target gets textInput synthesised from keydown", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {role: "button"});
    h.mousedown(panel);
    h.events.length = 0;

    h.keydown({key: "a", code: "KeyA"});

    expect(typesOf(h, panel)).toEqual(["keyDown", "textInput"]);
  });

  test("a textinput that is not the DOM active element still gets text", async () => {
    const h = await makeHarness();
    const field = h.create("textinput", {});
    h.input.focusHandle(field);
    h.win.doc.activeElement = null;
    h.events.length = 0;

    h.keydown({key: "b", code: "KeyB"});

    expect(typesOf(h, field)).toEqual(["keyDown", "textInput"]);
  });

  test("clicking a plain box off a focused textinput blurs it and stops its text", async () => {
    const {h, field} = await focusedField();
    const panel = h.create("box", {});
    h.mousedown(panel);
    h.events.length = 0;

    h.keydown({key: "a", code: "KeyA"});
    h.stage.fire("beforeinput", {target: h.el(field), data: "a", inputType: "insertText"});

    expect(sentOf(h, "textInput")).toEqual([]);
    expect(h.input.focusedNode()).toBeNull();
    expect(h.win.doc.activeElement).toBeNull();
  });

  test("a paste reaches the focused textinput", async () => {
    const {h, field, target} = await focusedField();

    h.stage.fire("beforeinput", {target, data: null, inputType: "insertFromPaste", dataTransfer: {getData: (format: string) => (format === "text/plain" ? "pasted" : "")}});

    expect(h.events).toEqual([{handle: field, event: {type: "textInput", text: "pasted", path: pathTo(h, field)}}]);
  });

  test("a drop reaches the focused textinput", async () => {
    const {h, field, target} = await focusedField();

    h.stage.fire("beforeinput", {target, data: null, inputType: "insertFromDrop", dataTransfer: {getData: () => "dropped"}});

    expect(h.events).toEqual([{handle: field, event: {type: "textInput", text: "dropped", path: pathTo(h, field)}}]);
  });
});

describe("web host IME composition", () => {
  test("composition text in progress is not committed as typed text", async () => {
    const {h, field, target} = await focusedField();

    h.stage.fire("compositionupdate", {target, data: "に"});
    h.stage.fire("beforeinput", {target, data: "に", inputType: "insertCompositionText"});
    h.stage.fire("compositionupdate", {target, data: "にほ"});
    h.stage.fire("beforeinput", {target, data: "にほ", inputType: "insertCompositionText"});

    const path = pathTo(h, field);
    expect(h.events).toEqual([
      {handle: field, event: {type: "compositionUpdate", text: "に", start: -1, length: -1, path}},
      {handle: field, event: {type: "compositionUpdate", text: "にほ", start: -1, length: -1, path}},
    ]);
  });

  test("ending a composition commits its text once", async () => {
    const {h, field, target} = await focusedField();

    h.stage.fire("beforeinput", {target, data: "日本", inputType: "insertFromComposition"});
    h.stage.fire("compositionend", {target, data: "日本"});

    const path = pathTo(h, field);
    expect(h.events).toEqual([
      {handle: field, event: {type: "compositionEnd", text: "日本", path}},
      {handle: field, event: {type: "textInput", text: "日本", path}},
    ]);
  });

  test("compositionstart reaches the field as compositionStart", async () => {
    const {h, field, target} = await focusedField();

    h.stage.fire("compositionstart", {target, data: ""});

    expect(h.events).toEqual([{handle: field, event: {type: "compositionStart", text: "", path: pathTo(h, field)}}]);
  });

  test("Enter that commits a composition is not sent as keyDown", async () => {
    const {h, field} = await focusedField();

    h.keydown({key: "Enter", code: "Enter", isComposing: true, keyCode: 229});
    h.win.fire("keyup", {key: "Enter", code: "Enter", isComposing: true, keyCode: 229});

    expect(typesOf(h, field)).toEqual([]);
  });

  test("a key sent with the IME process keyCode is not sent as keyDown", async () => {
    const {h, field} = await focusedField();

    h.keydown({key: "Process", code: "KeyA", keyCode: 229});

    expect(typesOf(h, field)).toEqual([]);
  });
});
