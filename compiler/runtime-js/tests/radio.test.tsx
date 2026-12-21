/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {elementFor} from "../src/dom/element.js";
import {formDataOf} from "../src/reconciler/form-data.js";
import {requestSubmit} from "../src/reconciler/forms-api.js";
import type {CrInstance} from "../src/reconciler/instance-types.js";
import {click, key, nodeById} from "./support/elements.js";
import {recordFocusPerTest} from "./support/focus-recorder.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();
const focused = recordFocusPerTest();

type Change = {target: {checked: boolean}};

async function checkedOf(...ids: string[]): Promise<unknown[]> {
  return Promise.all(ids.map(async (id) => nodeById(id).rawProps.checked));
}

function domChecked(node: CrInstance): boolean {
  return (elementFor(node) as unknown as {checked: boolean}).checked;
}

function submittedSizes(form: CrInstance): string[] {
  return (formDataOf(form) as unknown as FormData).getAll("size").map(String);
}

describe("radio group", () => {
  const sizes = (
    <box>
      <input id="a" type="radio" name="size" value="a" defaultChecked />
      <input id="b" type="radio" name="size" value="b" />
      <input id="c" type="radio" name="size" value="c" />
      <input id="other" type="radio" name="color" defaultChecked />
    </box>
  );

  test("picking a radio unchecks the rest of its group and leaves other groups alone", async () => {
    const root = await mount(sizes);

    click(nodeById("b"));

    expect(await checkedOf("a", "b", "other")).toEqual([false, true, true]);
    act(() => root.unmount());
  });

  test("ArrowDown moves the choice and focus to the next radio", async () => {
    const root = await mount(sizes);
    click(nodeById("b"));

    key(nodeById("b"), "ArrowDown");

    expect(await checkedOf("b", "c")).toEqual([false, true]);
    expect(focused.at(-1)).toBe(nodeById("c").hostHandle);
    act(() => root.unmount());
  });
});

describe("controlled radios", () => {
  let submits: number;

  function Sizes() {
    const [size, setSize] = useState("a");

    return (
      <form id="sizes" onSubmit={() => submits++}>
        {["a", "b"].map((value) => (
          <input key={value} id={value} type="radio" name="size" value={value} required checked={size === value} onChange={() => setSize(value)} />
        ))}
      </form>
    );
  }

  test("picking another radio moves the submitted value and unchecks the DOM radio", async () => {
    submits = 0;
    const root = await mount(<Sizes />);

    click(nodeById("b"));

    expect(submittedSizes(nodeById("sizes"))).toEqual(["b"]);
    expect(domChecked(nodeById("a"))).toBe(false);
    act(() => root.unmount());
  });

  test("moving the choice away and back reports the prop everywhere", async () => {
    submits = 0;
    const root = await mount(<Sizes />);
    const a = nodeById("a");
    const b = nodeById("b");

    click(b);
    click(a);

    expect([a.rawProps.checked, b.rawProps.checked]).toEqual([true, false]);
    expect(domChecked(a)).toBe(true);
    expect(submittedSizes(nodeById("sizes"))).toEqual(["a"]);
    act(() => root.unmount());
  });

  test("a required group checked through state lets the form submit", async () => {
    submits = 0;
    const root = await mount(<Sizes />);
    const form = nodeById("sizes");
    click(nodeById("b"));
    click(nodeById("a"));

    act(() => void requestSubmit(form));

    expect(submits).toBe(1);
    act(() => root.unmount());
  });

  test("a controlled radio whose handler ignores the change stays unchecked everywhere", async () => {
    const seen: boolean[] = [];
    const root = await mount(
      <form id="stuck">
        <input id="a" type="radio" name="size" value="a" checked onChange={() => {}} />
        <input id="b" type="radio" name="size" value="b" checked={false} onChange={(e: Change) => seen.push(e.target.checked)} />
      </form>,
    );

    click(nodeById("b"));

    expect(seen).toEqual([true]);
    expect(submittedSizes(nodeById("stuck"))).toEqual(["a"]);
    act(() => root.unmount());
  });
});
