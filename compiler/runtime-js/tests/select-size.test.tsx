/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrElement} from "../src/dom/element.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {hostProps, nodeById, nodesByTag} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {CTRL, type CrPicked, drag, marks, press, release, SHIFT} from "./support/listbox.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

beforeEach(() => {
  hostGlobals.__cr_native = {setFocus: () => {}, getNodeRect: () => null};
});

describe("<select size> height", () => {
  test.each([
    ["a multiple select shows four rows by default", {multiple: true}, 76],
    ["size sets the visible rows of a multiple select", {multiple: true, size: 7}, 130],
    ["size sets the visible rows of a single select", {size: 2}, 40],
  ])("%s", async (_, props, height) => {
    const root = await mount(
      <select id="sel" {...props}>
        <option>x</option>
      </select>,
    );

    expect(hostProps(nodeById("sel").hostHandle).height).toBe(height);
    act(() => root.unmount());
  });
});

describe("a single <select> with size above one", () => {
  let picks: string[];
  let root: CrRoot;
  const ref = {current: null as CrElement | null};

  async function mountSingleListbox(): Promise<void> {
    picks = [];
    root = await mount(
      <select id="sel" ref={ref} size={3} onChange={(e: CrPicked) => picks.push(e.target.value)}>
        <option value="a">Apple</option>
        <option value="b">Banana</option>
        <option value="c">Cherry</option>
      </select>,
    );
  }

  test("is a single-choice listbox without a dropdown label", async () => {
    await mountSingleListbox();
    const select = hostProps(nodeById("sel").hostHandle);

    expect(select.role).toBe("listbox");
    expect(select["aria-multiselectable"]).toBeUndefined();
    expect(nodesByTag("cr-select-label")).toEqual([]);
    act(() => root.unmount());
  });

  test("has no row chosen until one is picked", async () => {
    await mountSingleListbox();

    expect(ref.current?.selectedIndex).toBe(-1);
    act(() => root.unmount());
  });

  test("Ctrl and Shift clicks still pick just the one clicked row", async () => {
    await mountSingleListbox();

    await press(2, CTRL);
    await press(0, SHIFT);

    expect(picks).toEqual(["c", "a"]);
    expect(await marks()).toEqual([true, false, false]);
    act(() => root.unmount());
  });

  test("a drag moves the one chosen row with the pointer", async () => {
    await mountSingleListbox();

    await drag(0, [1, 2]);

    expect(await marks()).toEqual([false, false, true]);
    act(() => root.unmount());
  });

  test("a drag reports the chosen row once, at pointer up", async () => {
    await mountSingleListbox();

    await drag(0, [1, 2]);
    expect(picks).toEqual([]);
    await release(2);

    expect(picks).toEqual(["c"]);
    act(() => root.unmount());
  });
});
