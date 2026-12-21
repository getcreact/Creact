/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {$, input, installDomElementHarness, layoutRowsPage, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

beforeEach(async () => {
  await mount(rowsPage());
});

describe("focus and blur", () => {
  beforeEach(() => {
    layoutRowsPage();
  });

  test("focus({preventScroll}) focuses without scrolling", () => {
    $("e").focus({preventScroll: true});

    expect(native.focused).toEqual([handleById("e")]);
    expect($("scroller").scrollTop).toBe(0);
  });

  test("focus() scrolls the element into view", () => {
    $("e").focus();

    expect($("scroller").scrollTop).toBe(150);
  });

  test("blur on an element that is not focused leaves focus alone", () => {
    $("e").focus();
    $("e").blur();

    expect(native.focused).toEqual([handleById("e")]);
  });

  test("blur on the focused element clears focus", () => {
    input.send(handleById("e"), {type: "focus"});
    $("e").blur();

    expect(native.focused.at(-1)).toBe(0);
  });
});

describe("text field state", () => {
  test("value, selectionStart and placeholder come from props without engine state", () => {
    expect([$("field").value, $("field").selectionStart, $("field").placeholder]).toEqual(["hello", 5, "Name"]);
  });

  test("value and selection come from the engine when it has them", () => {
    native.text.set(handleById("field"), {value: "hello world", start: 2, end: 4, backward: true});
    const field = $("field");

    expect([field.value, field.selectionStart, field.selectionEnd, field.selectionDirection]).toEqual(["hello world", 2, 4, "backward"]);
  });

  test("setSelectionRange clamps to the value and sends the range to the engine", () => {
    native.text.set(handleById("field"), {value: "hello world", start: 2, end: 4, backward: true});
    $("field").setSelectionRange(1, 99);

    expect(native.text.get(handleById("field"))).toMatchObject({start: 1, end: 11, backward: false});
  });

  test("select() selects the whole value", () => {
    native.text.set(handleById("field"), {value: "hello world", start: 2, end: 4, backward: true});
    $("field").select();

    expect(native.text.get(handleById("field"))).toMatchObject({start: 0, end: 11});
  });

  test("an element that is not a text field has no selection", () => {
    expect($("a").selectionStart).toBeNull();
  });
});
