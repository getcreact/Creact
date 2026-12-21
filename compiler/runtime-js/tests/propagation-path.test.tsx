/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrRoot} from "../src/reconciler/root.js";
import {nodeById} from "./support/elements.js";
import {input, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

type Change = {target: {checked: boolean}};

const POINTER = {x: 0, y: 0, localX: 0, localY: 0, button: 0};

async function sendWithPath(id: string, event: Record<string, unknown>): Promise<void> {
  const node = nodeById(id);
  act(() => {
    input.send(node.hostHandle, {...POINTER, ...event, path: [node.hostHandle]});
  });
}

let submits: number;
let toggles: boolean[];
let root: CrRoot;

async function mountForm(): Promise<void> {
  submits = 0;
  toggles = [];
  root = await mount(
    <form onSubmit={() => submits++}>
      <input id="box" type="checkbox" onChange={(e: Change) => toggles.push(e.target.checked)} />
      <input id="field" />
      <button id="go">Go</button>
    </form>,
  );
}

describe("hosts that send the propagation path", () => {
  test("a checkbox click toggles it once", async () => {
    await mountForm();

    await sendWithPath("box", {type: "click"});

    expect(toggles).toEqual([true]);
    act(() => root.unmount());
  });

  test("Enter in a field submits once", async () => {
    await mountForm();

    await sendWithPath("field", {type: "keyDown", key: "Enter", code: "Enter"});

    expect(submits).toBe(1);
    act(() => root.unmount());
  });

  test("a submit button click submits once", async () => {
    await mountForm();

    await sendWithPath("go", {type: "click"});

    expect(submits).toBe(1);
    act(() => root.unmount());
  });
});
