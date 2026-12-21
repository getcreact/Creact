/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {act, useState} from "react";

import type {CrElement} from "../src/dom/element.js";
import {formDataOf} from "../src/reconciler/form-data.js";
import {resetForm} from "../src/reconciler/forms-api.js";
import type {CrInstance} from "../src/reconciler/instance-types.js";
import {hostProps, nodeById, nodeByTag, nodesByTag} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {CTRL, type CrPicked, marks, option, press, valuesOf} from "./support/listbox.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

beforeEach(() => {
  hostGlobals.__cr_native = {setFocus: () => {}, getNodeRect: () => null};
});

describe("a controlled <select multiple>", () => {
  function Controlled() {
    const [value, setValue] = useState<string[]>(["a"]);

    return (
      <select
        id="sel"
        multiple
        value={value}
        onChange={(e: CrPicked) => {
          const next = valuesOf(e.target);
          if (!next.includes("e")) setValue(next);
        }}
      >
        <option value="a">Apple</option>
        <option value="b">Banana</option>
        <option value="e">Elder</option>
      </select>
    );
  }

  test("shows a change the app accepts", async () => {
    const root = await mount(<Controlled />);

    await press(1, CTRL);

    expect(await marks()).toEqual([true, true, false]);
    act(() => root.unmount());
  });

  test("undoes a change the app rejects", async () => {
    const root = await mount(<Controlled />);

    await press(2, CTRL);

    expect(await marks()).toEqual([true, false, false]);
    act(() => root.unmount());
  });
});

describe("the <select multiple> element", () => {
  async function mountMultiple(): Promise<{select: CrElement; unmount(): void}> {
    const ref = {current: null as CrElement | null};
    const root = await mount(
      <select ref={ref} multiple defaultValue={["y", "z"]}>
        <option>x</option>
        <option>y</option>
        <option value="z">Zed</option>
      </select>,
    );
    if (!ref.current) throw new Error("the select ref was not attached");

    return {select: ref.current, unmount: () => act(() => root.unmount())};
  }

  test("reports multiple, and value and selectedIndex of the first chosen option", async () => {
    const {select, unmount} = await mountMultiple();

    expect([select.multiple, select.value, select.selectedIndex]).toEqual([true, "y", 1]);
    unmount();
  });

  test("lists options by value, falling back to their text", async () => {
    const {select, unmount} = await mountMultiple();

    expect(select.options.map((o) => o.value)).toEqual(["x", "y", "z"]);
    unmount();
  });

  test("lists the chosen options and flags each option's selected state", async () => {
    const {select, unmount} = await mountMultiple();

    expect(select.selectedOptions.map((o) => o.value)).toEqual(["y", "z"]);
    expect(select.options.map((o) => o.selected)).toEqual([false, true, true]);
    unmount();
  });
});

describe("<select multiple> in a form", () => {
  function entriesOf(form: CrInstance): [string, string][] {
    return [...(formDataOf(form) as unknown as {entries(): Iterable<[string, string]>}).entries()];
  }

  async function mountForm(): Promise<{form: CrInstance; unmount(): void}> {
    const root = await mount(
      <form id="f">
        <select name="pick" multiple defaultValue={["a", "c", "gone"]}>
          <option value="a">A</option>
          <option value="b">B</option>
          <option value="c" disabled>
            C
          </option>
        </select>
      </form>,
    );

    return {form: nodeById("f"), unmount: () => act(() => root.unmount())};
  }

  test("form data has one entry per chosen enabled option", async () => {
    const {form, unmount} = await mountForm();

    expect(entriesOf(form)).toEqual([["pick", "a"]]);
    await press(1);
    expect(entriesOf(form)).toEqual([["pick", "b"]]);
    unmount();
  });

  test("a reset restores the default options, disabled ones included", async () => {
    const {form, unmount} = await mountForm();
    await press(1);

    act(() => resetForm(form));

    expect(entriesOf(form)).toEqual([["pick", "a"]]);
    expect(await marks()).toEqual([true, false, true]);
    unmount();
  });
});

describe("toggling multiple", () => {
  let setMultiple: (on: boolean) => void = () => {};

  function Toggle() {
    const [multiple, set] = useState(false);
    setMultiple = set;

    return (
      <select multiple={multiple}>
        <optgroup label="Fruit">
          <option value="a">Apple</option>
        </optgroup>
        <option value="b">Banana</option>
      </select>
    );
  }

  test("turning multiple on drops the dropdown label and shows groups and rows", async () => {
    const root = await mount(<Toggle />);
    expect(nodesByTag("cr-select-label")).toHaveLength(1);

    act(() => setMultiple(true));

    expect(nodesByTag("cr-select-label")).toEqual([]);
    expect(hostProps(nodeByTag("optgroup").hostHandle).display).not.toBe("none");
    expect(hostProps(nodeByTag("cr-optgroup-label").hostHandle).text).toBe("Fruit");
    expect(hostProps((await option(0)).hostHandle).role).toBe("option");
    act(() => root.unmount());
  });

  test("turning multiple off again hides groups and rows and restores the label", async () => {
    const root = await mount(<Toggle />);
    act(() => setMultiple(true));
    const group = nodeByTag("optgroup");

    act(() => setMultiple(false));

    expect(nodesByTag("cr-optgroup-label")).toEqual([]);
    expect(hostProps(group.hostHandle).display).toBe("none");
    expect(hostProps((await option(0)).hostHandle).display).toBe("none");
    expect(nodesByTag("cr-select-label")).toHaveLength(1);
    act(() => root.unmount());
  });
});
