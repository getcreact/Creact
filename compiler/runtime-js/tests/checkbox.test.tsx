/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {click, hostProps, hostTree, key, nodeById, nodeByTag} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

type Change = {target: {checked: boolean}};

describe("checkbox", () => {
  test("renders as a focusable, unchecked box", async () => {
    const root = await mount(<input id="box" type="checkbox" />);
    const box = nodeById("box");

    expect(box.type).toBe("box");
    expect(box.rawProps.checked).toBe(false);
    expect(hostProps(box.hostHandle).tabIndex).toBe(0);
    act(() => root.unmount());
  });

  test("each click toggles an uncontrolled checkbox and onChange sees the new state", async () => {
    const seen: boolean[] = [];
    const root = await mount(<input id="box" type="checkbox" onChange={(e: Change) => seen.push(e.target.checked)} />);
    const box = nodeById("box");

    click(box);
    expect(seen).toEqual([true]);
    expect(box.rawProps.checked).toBe(true);

    click(box);
    expect(seen).toEqual([true, false]);
    expect(box.rawProps.checked).toBe(false);
    act(() => root.unmount());
  });

  test("Space toggles a controlled checkbox through its state", async () => {
    function Live() {
      const [on, setOn] = useState(false);

      return <input id="live" type="checkbox" checked={on} onChange={(e: Change) => setOn(e.target.checked)} />;
    }

    const root = await mount(<Live />);
    const live = nodeById("live");

    key(live, " ");

    expect(live.rawProps.checked).toBe(true);
    act(() => root.unmount());
  });

  test("a controlled checkbox whose handler ignores the change keeps its prop", async () => {
    let rejected = 0;
    const root = await mount(<input id="stuck" type="checkbox" checked={false} onChange={() => rejected++} />);
    const stuck = nodeById("stuck");

    click(stuck);

    expect(rejected).toBe(1);
    expect(stuck.rawProps.checked).toBe(false);
    act(() => root.unmount());
  });
});

describe("checkbox drawing", () => {
  test("the UA sheet draws a 13px box", async () => {
    const root = await mount(<input id="box" type="checkbox" />);

    expect(hostProps(nodeById("box").hostHandle).width).toBe(13);
    act(() => root.unmount());
  });

  test("a checked box fills with its used accent-color and the mark takes the accent text color", async () => {
    const root = await mount(<input id="box" type="checkbox" />);
    const box = nodeById("box");

    click(box);

    expect(hostProps(box.hostHandle).backgroundColor).toBe("-creact-accent-color");
    expect(hostProps(nodeByTag("cr-checkmark").hostHandle).borderColor).toBe("-creact-accent-color-text");
    act(() => root.unmount());
  });

  test("the check mark is an internal child part carrying the checked state", async () => {
    const root = await mount(<input id="box" type="checkbox" defaultChecked />);
    const mark = nodeByTag("cr-checkmark");

    expect(hostTree().get(nodeById("box").hostHandle)?.children).toContain(mark.hostHandle);
    expect(mark.rawProps.checked).toBe(true);
    act(() => root.unmount());
  });
});

describe("checkbox labels and disabling", () => {
  test("clicking a label toggles its checkbox", async () => {
    const root = await mount(
      <box>
        <label id="lab" htmlFor="box">
          Done
        </label>
        <input id="box" type="checkbox" />
      </box>,
    );

    click(nodeById("lab"));

    expect(nodeById("box").rawProps.checked).toBe(true);
    act(() => root.unmount());
  });

  test("a disabled checkbox ignores clicks", async () => {
    const root = await mount(<input id="off" type="checkbox" disabled />);

    click(nodeById("off"));

    expect(nodeById("off").rawProps.checked).toBe(false);
    act(() => root.unmount());
  });
});
