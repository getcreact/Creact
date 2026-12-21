/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {elementFor} from "../src/dom/element.js";
import {click, key, nodeById, nodesByTag, pointer} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

const disabledFieldset = (
  <fieldset disabled>
    <input id="box" type="checkbox" />
    <label id="label">
      <input id="labelled" type="checkbox" />
    </label>
    <input id="one" type="radio" name="n" defaultChecked />
    <input id="two" type="radio" name="n" />
    <select id="pick" defaultValue="a">
      <option value="a">A</option>
      <option value="b">B</option>
    </select>
  </fieldset>
);

async function isChecked(id: string): Promise<unknown> {
  return nodeById(id).rawProps.checked;
}

describe("a disabled fieldset", () => {
  test("its checkbox ignores clicks and Space", async () => {
    const root = await mount(disabledFieldset);

    click(nodeById("box"));
    key(nodeById("box"), " ");

    expect(await isChecked("box")).toBe(false);
    act(() => root.unmount());
  });

  test("a label inside it does not toggle its checkbox", async () => {
    const root = await mount(disabledFieldset);

    click(nodeById("label"));

    expect(await isChecked("labelled")).toBe(false);
    act(() => root.unmount());
  });

  test("its radios ignore arrow keys", async () => {
    const root = await mount(disabledFieldset);

    key(nodeById("one"), "ArrowDown");

    expect(await isChecked("two")).toBe(false);
    act(() => root.unmount());
  });

  test("its select opens no popup on press", async () => {
    const root = await mount(disabledFieldset);

    pointer(nodeById("pick"), "pointerDown");

    expect(nodesByTag("cr-select-popup")).toEqual([]);
    act(() => root.unmount());
  });

  test("its select keeps its value on arrow keys", async () => {
    const root = await mount(disabledFieldset);
    const pick = nodeById("pick");

    key(pick, "ArrowDown");

    expect((elementFor(pick) as unknown as {value: string}).value).toBe("a");
    act(() => root.unmount());
  });
});
