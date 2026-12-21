/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrInstance} from "../src/reconciler/instance-types.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {hostProps, key, nodeById, nodeByTag, pointer} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

type Change = {target: {value: string}};

const TRACK = {tw: 100};

let values: string[];
let root: CrRoot;

async function mountRange(step?: number | string): Promise<CrInstance> {
  values = [];
  root = await mount(<input id="r" type="range" min={0} max={10} step={step} defaultValue={5} onChange={(e: Change) => values.push(e.target.value)} />);

  return nodeById("r");
}

describe("range input", () => {
  test("places the thumb at the value's share of the track", async () => {
    await mountRange();
    const thumb = hostProps(nodeByTag("cr-range-thumb").hostHandle);

    expect(thumb).toMatchObject({position: "absolute", left: "50.000%"});
    act(() => root.unmount());
  });

  test("a press sets the value from the pointer position", async () => {
    const range = await mountRange();

    pointer(range, "pointerDown", {localX: 20, ...TRACK});

    expect(values).toEqual(["2"]);
    act(() => root.unmount());
  });

  test("a drag follows the pointer until it is released", async () => {
    const range = await mountRange();

    pointer(range, "pointerDown", {localX: 20, ...TRACK});
    pointer(range, "pointerMove", {localX: 80, ...TRACK});
    pointer(range, "pointerUp", {localX: 80, ...TRACK});
    pointer(range, "pointerMove", {localX: 10, ...TRACK});

    expect(values).toEqual(["2", "8"]);
    act(() => root.unmount());
  });

  test("ArrowRight steps up by one and End jumps to max", async () => {
    const range = await mountRange();

    key(range, "ArrowRight");
    key(range, "End");

    expect(values).toEqual(["6", "10"]);
    act(() => root.unmount());
  });
});

describe("range step", () => {
  test.each([0, -2, "abc"])("step=%p falls back to the default step of 1", async (step) => {
    const range = await mountRange(step);
    key(range, "ArrowRight");
    key(range, "ArrowRight");

    expect(values).toEqual(["6", "7"]);
    act(() => root.unmount());
  });
});
