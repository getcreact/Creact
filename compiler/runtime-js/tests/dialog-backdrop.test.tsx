/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, createElement, useState} from "react";

import {attached, backdropHandle, backdropHandleOrNull, clickHandle, elementRef} from "./support/dialog.js";
import {hostTree} from "./support/elements.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

function parentOf(handle: number): number {
  for (const [parent, node] of hostTree()) if (node.children.includes(handle)) return parent;

  throw new Error(`handle ${handle} has no parent`);
}

describe("the modal backdrop", () => {
  test("a click on the backdrop is a click on the dialog itself", async () => {
    const ref = elementRef();
    const targetIsDialog: boolean[] = [];
    const root = await mount(
      createElement("dialog", {
        ref,
        onClick: (e: {target: unknown; currentTarget: unknown}) => {
          targetIsDialog.push(e.target === e.currentTarget);
        },
      }),
    );
    act(() => attached(ref).showModal());

    clickHandle(backdropHandle());

    expect(targetIsDialog).toEqual([true]);
    act(() => root.unmount());
  });

  test("unmounting an open modal removes its backdrop", async () => {
    const ref = elementRef();
    let setShown: (on: boolean) => void = () => {};
    function App() {
      const [on, set] = useState(true);
      setShown = set;

      return on ? createElement("dialog", {ref}) : null;
    }
    const root = await mount(<App />);
    act(() => attached(ref).showModal());
    expect(backdropHandleOrNull()).not.toBeNull();

    await act(async () => setShown(false));

    expect(backdropHandleOrNull()).toBeNull();
    act(() => root.unmount());
  });

  test("stays live in its own root when another root mounts and unmounts", async () => {
    const ref = elementRef();
    const first = await mount(<box>{createElement("dialog", {ref})}</box>);
    const firstRoot = engine.callsOf("setRoot")[0]?.args[0];
    const second = await mount(<box />);
    act(() => attached(ref).showModal());

    act(() => second.unmount());

    const backdrop = backdropHandle();
    expect(engine.liveHandles().has(backdrop)).toBe(true);
    expect(hostTree().get(firstRoot as number)?.children).toContain(parentOf(backdrop));
    act(() => first.unmount());
  });
});
