/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {act, useState} from "react";

import type {CrElement} from "../src/dom/element.js";
import {popupOf} from "../src/reconciler/elements/select-popup.js";
import {resetForm} from "../src/reconciler/forms-api.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {click, hostProps, key, nodeById, nodeByTag, nodesByTag, pointer} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

beforeEach(() => {
  hostGlobals.__cr_native = {setFocus: () => {}, getNodeRect: () => ({x: 10, y: 20, w: 100, h: 24})};
  hostGlobals.__cr_viewport = {width: 800, height: 600};
});

type Change = {target: {value: string}};

function Picker({onPick}: {onPick: (value: string) => void}) {
  const [value, setValue] = useState("b");

  return (
    <select
      id="sel"
      value={value}
      onChange={(e: Change) => {
        onPick(e.target.value);
        setValue(e.target.value);
      }}
    >
      <option value="a">Apple</option>
      <option value="b">Banana</option>
      <option value="c" disabled>
        Cherry
      </option>
      <option value="d">Date</option>
    </select>
  );
}

let picks: string[];
let root: CrRoot;

async function mountPicker(): Promise<void> {
  picks = [];
  root = await mount(<Picker onPick={(value) => picks.push(value)} />);
}

function openPopup() {
  const popup = popupOf(nodeById("sel"));
  if (!popup) throw new Error("the select popup is not open");

  return popup;
}

async function labelText(): Promise<unknown> {
  return hostProps(nodeByTag("cr-select-label").hostHandle).text;
}

describe("<select> dropdown", () => {
  test("shows the chosen option's label", async () => {
    await mountPicker();

    expect(await labelText()).toBe("Banana");
    act(() => root.unmount());
  });

  test("does not draw its options in place", async () => {
    await mountPicker();

    expect(nodesByTag("option").map((o) => hostProps(o.hostHandle).display)).toEqual(["none", "none", "none", "none"]);
    act(() => root.unmount());
  });
});

describe("<select> popup", () => {
  test("a press opens a popup above a top-layer backdrop with the chosen row active", async () => {
    await mountPicker();

    pointer(nodeById("sel"), "pointerDown");

    expect(Number(hostProps(nodeByTag("cr-select-backdrop").hostHandle).__crTopLayer)).toBeGreaterThan(0);
    expect(openPopup().active).toBe(1);
    act(() => root.unmount());
  });

  test("clicking a row picks it, closes the popup and relabels the select", async () => {
    await mountPicker();
    pointer(nodeById("sel"), "pointerDown");
    const [firstRow] = openPopup().rows;
    if (!firstRow) throw new Error("the popup has no rows");

    click(firstRow);

    expect(picks).toEqual(["a"]);
    expect(popupOf(nodeById("sel"))).toBeNull();
    expect(await labelText()).toBe("Apple");
    act(() => root.unmount());
  });

  test("a press on the backdrop closes the popup without picking", async () => {
    await mountPicker();

    pointer(nodeById("sel"), "pointerDown");
    pointer(nodeByTag("cr-select-backdrop"), "pointerDown");

    expect(popupOf(nodeById("sel"))).toBeNull();
    expect(picks).toEqual([]);
    act(() => root.unmount());
  });
});

describe("<select> keyboard", () => {
  test("arrows change the choice while closed, skipping disabled options", async () => {
    await mountPicker();
    const select = nodeById("sel");

    key(select, "ArrowDown");
    key(select, "ArrowUp");

    expect(picks).toEqual(["d", "b"]);
    expect(popupOf(nodeById("sel"))).toBeNull();
    act(() => root.unmount());
  });

  test("Enter opens the popup, and Enter on a row picks it and closes", async () => {
    await mountPicker();
    const select = nodeById("sel");

    key(select, "Enter");
    expect(popupOf(nodeById("sel"))).not.toBeNull();
    key(select, "ArrowUp");
    key(select, "Enter");

    expect(picks).toEqual(["a"]);
    expect(popupOf(nodeById("sel"))).toBeNull();
    act(() => root.unmount());
  });

  test("Space opens the popup and Escape closes it without picking", async () => {
    await mountPicker();
    const select = nodeById("sel");

    key(select, " ");
    expect(popupOf(nodeById("sel"))).not.toBeNull();
    key(select, "Escape");

    expect(popupOf(nodeById("sel"))).toBeNull();
    expect(picks).toEqual([]);
    act(() => root.unmount());
  });
});

describe("<select> dropdown value", () => {
  async function mountUnmatched(): Promise<{select: CrElement; unmount(): void}> {
    const ref = {current: null as CrElement | null};
    const mounted = await mount(
      <select ref={ref} value="missing" onChange={() => {}}>
        <option value="a" disabled>
          A
        </option>
        <option value="b">B</option>
      </select>,
    );
    if (!ref.current) throw new Error("the select ref was not attached");

    return {select: ref.current, unmount: () => act(() => mounted.unmount())};
  }

  test("a value that matches no option shows the first enabled option, as react-dom does", async () => {
    const {unmount} = await mountUnmatched();

    expect(await labelText()).toBe("B");
    unmount();
  });

  test("a value that matches no option reports the first enabled option", async () => {
    const {select, unmount} = await mountUnmatched();

    expect([select.value, select.selectedIndex]).toEqual(["b", 1]);
    unmount();
  });

  test("a form reset puts the label back on the default option", async () => {
    const mounted = await mount(
      <form id="f">
        <select id="sel" defaultValue="a">
          <option value="a">A</option>
          <option value="b">B</option>
        </select>
      </form>,
    );
    key(nodeById("sel"), "ArrowDown");
    expect(await labelText()).toBe("B");

    const form = nodeById("f");
    act(() => resetForm(form));

    expect(await labelText()).toBe("A");
    act(() => mounted.unmount());
  });
});
