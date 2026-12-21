/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrRoot} from "../src/reconciler/root.js";
import {ElementRef} from "./support/element-ref.js";
import {click, key, nodeById} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

let root: CrRoot | null = null;

beforeEach(() => {
  hostGlobals.__cr_native = {setFocus: () => {}};
});

afterEach(() => {
  if (root) act(() => root?.unmount());
  root = null;
});

describe("an uncontrolled checkbox", () => {
  const ref = new ElementRef();

  beforeEach(async () => {
    root = await mount(<input id="box" ref={ref} type="checkbox" />);
  });

  test("starts unchecked with the value 'on'", () => {
    expect([ref.element.checked, ref.element.value]).toEqual([false, "on"]);
  });

  test("checked follows user toggles", async () => {
    click(nodeById("box"));
    const afterFirst = ref.element.checked;
    click(nodeById("box"));

    expect([afterFirst, ref.element.checked]).toEqual([true, false]);
  });
});

test("the change event's target is the element itself, with the new checked state", async () => {
  const ref = new ElementRef();
  const seen: unknown[] = [];
  root = await mount(<input id="box" ref={ref} type="checkbox" onChange={(e: {target: unknown}) => seen.push(e.target)} />);
  click(nodeById("box"));

  expect(seen).toEqual([ref.element]);
  expect(ref.element.checked).toBe(true);
});

test("checking one radio unchecks the others in the group", async () => {
  const a = new ElementRef();
  const b = new ElementRef();
  root = await mount(
    <box>
      <input id="a" ref={a} type="radio" name="size" defaultChecked />
      <input id="b" ref={b} type="radio" name="size" />
    </box>,
  );
  click(nodeById("b"));

  expect([a.element.checked, b.element.checked]).toEqual([false, true]);
});

describe("an uncontrolled select", () => {
  const ref = new ElementRef();

  beforeEach(async () => {
    root = await mount(
      <select id="sel" ref={ref} defaultValue="b">
        <option value="a">Apple</option>
        <option value="b">Banana</option>
        <option value="c">Cherry</option>
      </select>,
    );
  });

  test("starts on its default value", () => {
    expect([ref.element.value, ref.element.selectedIndex]).toEqual(["b", 1]);
  });

  test("value and selectedIndex follow the user's pick", async () => {
    key(nodeById("sel"), "ArrowDown");

    expect([ref.element.value, ref.element.selectedIndex]).toEqual(["c", 2]);
  });
});

test("a select with no value starts on its first option", async () => {
  const ref = new ElementRef();
  root = await mount(
    <select ref={ref}>
      <option value="x">X</option>
      <option value="y">Y</option>
    </select>,
  );

  expect([ref.element.value, ref.element.selectedIndex]).toEqual(["x", 0]);
});
