/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrElement} from "../src/dom/element.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {hostProps, nodeById, nodesByTag, pointer} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {CTRL, type CrPicked, drag, Fruits, marks, option, press, release, SHIFT, valuesOf} from "./support/listbox.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

beforeEach(() => {
  hostGlobals.__cr_native = {setFocus: () => {}, getNodeRect: () => null};
});

let picks: string[][];
let root: CrRoot;

async function mountFruits(): Promise<void> {
  picks = [];
  root = await mount(<Fruits onPick={(values) => picks.push(values)} />);
}

describe("<select multiple> rendering", () => {
  test("is a listbox with its options drawn in place as rows", async () => {
    const root = await mount(<Fruits initial={["a", "d"]} />);

    expect(hostProps(nodeById("sel").hostHandle).role).toBe("listbox");
    expect(nodesByTag("option").map((o) => hostProps(o.hostHandle).display === "none")).toEqual([false, false, false, false, false]);
    act(() => root.unmount());
  });

  test("marks the chosen rows", async () => {
    const root = await mount(<Fruits initial={["a", "d"]} />);

    expect(await marks()).toEqual([true, false, false, true, false]);
    act(() => root.unmount());
  });

  test("draws no dropdown label", async () => {
    const root = await mount(<Fruits initial={["a", "d"]} />);

    expect(nodesByTag("cr-select-label")).toEqual([]);
    act(() => root.unmount());
  });
});

describe("<select multiple> pointer picking", () => {
  test("a click picks only that row", async () => {
    await mountFruits();

    await press(0);

    expect(picks).toEqual([["a"]]);
    expect(await marks()).toEqual([true, false, false, false, false]);
    act(() => root.unmount());
  });

  test("Ctrl+click toggles a row in and out of the selection", async () => {
    await mountFruits();

    await press(0);
    await press(3, CTRL);
    await press(0, CTRL);

    expect(picks).toEqual([["a"], ["a", "d"], ["d"]]);
    act(() => root.unmount());
  });

  test("a click on a disabled row picks nothing", async () => {
    await mountFruits();

    await press(2);

    expect(picks).toEqual([]);
    act(() => root.unmount());
  });

  test("Shift+click picks the range from the last pick, skipping disabled rows", async () => {
    await mountFruits();

    await press(1);
    await press(2);
    await press(4, SHIFT);

    expect(picks).toEqual([["b", "d", "e"]]);
    expect(await marks()).toEqual([false, true, false, true, true]);
    act(() => root.unmount());
  });
});

describe("<select multiple> dragging", () => {
  test("dragging with the button held extends the range from the pressed row", async () => {
    await mountFruits();

    await drag(0, [1, 3]);
    await release(3);
    pointer(await option(4), "pointerMove", {buttons: 0});

    expect(picks).toEqual([["a", "b", "d"]]);
    expect(await marks()).toEqual([true, true, false, true, false]);
    act(() => root.unmount());
  });

  test("a drag that ends on the selection it started from fires nothing", async () => {
    await mountFruits();

    await drag(1, [3, 1]);
    await release(1);

    expect(picks).toEqual([]);
    expect(await marks()).toEqual([false, true, false, false, false]);
    act(() => root.unmount());
  });

  describe("input and change during a drag", () => {
    let events: string[];
    const ref = {current: null as CrElement | null};

    async function mountWithEvents(): Promise<void> {
      events = [];
      root = await mount(
        <select ref={ref} multiple onInput={(e: CrPicked) => events.push(`input ${valuesOf(e.target)}`)} onChange={(e: CrPicked) => events.push(`change ${valuesOf(e.target)}`)}>
          <option value="a">Apple</option>
          <option value="b">Banana</option>
          <option value="c">Cherry</option>
        </select>,
      );
    }

    test("each drag step shows at once, without firing events", async () => {
      await mountWithEvents();

      await drag(0, [2]);

      expect(await marks()).toEqual([true, true, true]);
      expect(ref.current && valuesOf(ref.current)).toEqual(["a", "b", "c"]);
      expect(events).toEqual([]);
      act(() => root.unmount());
    });

    test("input and change fire once, at pointer up", async () => {
      await mountWithEvents();

      await drag(0, [2]);
      await release(2);

      expect(events).toEqual(["input a,b,c", "change a,b,c"]);
      act(() => root.unmount());
    });
  });
});
