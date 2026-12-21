/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {formDataOf} from "../src/reconciler/form-data.js";
import type {CrInstance} from "../src/reconciler/instance-types.js";
import {click, hostProps, nodeById, typeInto} from "./support/elements.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

function propsSentAfter(node: CrInstance, run: () => void): Record<string, unknown>[] {
  const before = engine.propsSentTo(node.hostHandle).length;
  run();

  return engine.propsSentTo(node.hostHandle).slice(before);
}

describe("formDataOf", () => {
  test("holds the successful controls, in tree order", async () => {
    const root = await mount(
      <form id="f">
        <input id="text" name="title" defaultValue="Milk" />
        <input name="off" disabled defaultValue="x" />
        <input id="box" type="checkbox" name="done" defaultChecked />
        <input type="checkbox" name="skipped" />
        <input type="radio" name="size" value="s" />
        <input type="radio" name="size" value="l" defaultChecked />
        <select name="list" defaultValue="b">
          <option value="a">A</option>
          <option value="b">B</option>
        </select>
        <textarea name="notes" defaultValue="n" />
        <button id="go" name="via" value="button">
          Go
        </button>
      </form>,
    );
    typeInto(nodeById("text"), "Eggs");

    const data = formDataOf(nodeById("f"), nodeById("go")) as unknown as {entries(): Iterable<[string, string]>};

    expect([...data.entries()]).toEqual([
      ["title", "Eggs"],
      ["done", "on"],
      ["size", "l"],
      ["list", "b"],
      ["notes", "n"],
      ["via", "button"],
    ]);
    act(() => root.unmount());
  });
});

describe("form reset", () => {
  async function mountResettableForm(onReset: () => void) {
    return mount(
      <form onReset={onReset}>
        <input id="text" defaultValue="start" />
        <input id="box" type="checkbox" />
        <button id="reset" type="reset">
          Reset
        </button>
      </form>,
    );
  }

  test("a reset button fires onReset once", async () => {
    let resets = 0;
    const root = await mountResettableForm(() => resets++);

    click(nodeById("reset"));

    expect(resets).toBe(1);
    act(() => root.unmount());
  });

  test("a reset restores a typed field's default value", async () => {
    const root = await mountResettableForm(() => {});
    const text = nodeById("text");
    typeInto(text, "typed");

    click(nodeById("reset"));

    expect(hostProps(text.hostHandle).value).toBe("start");
    act(() => root.unmount());
  });

  test("a reset unchecks a checkbox the user checked", async () => {
    const root = await mountResettableForm(() => {});
    const box = nodeById("box");
    click(box);
    expect(box.rawProps.checked).toBe(true);

    click(nodeById("reset"));

    expect(box.rawProps.checked).toBe(false);
    act(() => root.unmount());
  });
});

describe("form reset with controlled fields", () => {
  let checkboxChanges: boolean[];

  function Search() {
    const [query, setQuery] = useState("abc");
    const [on, setOn] = useState(true);

    return (
      <form>
        <input id="q" value={query} onChange={(e: {value: string}) => setQuery(e.value)} />
        <textarea id="notes" value="kept" onChange={() => {}} />
        <input
          id="on"
          type="checkbox"
          checked={on}
          onChange={(e: {target: {checked: boolean}}) => {
            checkboxChanges.push(e.target.checked);
            setOn(e.target.checked);
          }}
        />
        <button id="reset" type="reset">
          Reset
        </button>
      </form>
    );
  }

  test.each([
    ["an input", "q", "abc"],
    ["a textarea", "notes", "kept"],
  ])("a reset sends nothing to %s and it keeps its React state", async (_, id, value) => {
    checkboxChanges = [];
    const root = await mount(<Search />);
    const field = nodeById(id);
    const reset = nodeById("reset");

    expect(propsSentAfter(field, () => click(reset))).toEqual([]);
    expect(hostProps(field.hostHandle).value).toBe(value);
    act(() => root.unmount());
  });

  test("a reset keeps a controlled checkbox checked and still lets the user toggle it", async () => {
    checkboxChanges = [];
    const root = await mount(<Search />);
    const on = nodeById("on");

    click(nodeById("reset"));
    expect(on.rawProps.checked).toBe(true);

    click(on);
    expect(checkboxChanges).toEqual([false]);
    expect(on.rawProps.checked).toBe(false);
    act(() => root.unmount());
  });

  test("a function action's automatic reset keeps a controlled field's value", async () => {
    function ActionSearch() {
      const [query] = useState("abc");

      return (
        <form action={() => {}}>
          <input id="q" name="q" value={query} onChange={() => {}} />
          <button id="go">Go</button>
        </form>
      );
    }

    const root = await mount(<ActionSearch />);
    const q = nodeById("q");
    const before = engine.propsSentTo(q.hostHandle).length;

    await act(async () => {
      click(nodeById("go"));
    });

    expect(engine.propsSentTo(q.hostHandle).slice(before)).toEqual([]);
    expect(hostProps(q.hostHandle).value).toBe("abc");
    act(() => root.unmount());
  });
});

describe("field values", () => {
  test("an uncontrolled field starts from defaultValue", async () => {
    const root = await mount(<input id="un" defaultValue="d" />);

    expect(hostProps(nodeById("un").hostHandle).value).toBe("d");
    act(() => root.unmount());
  });

  test("typing into an uncontrolled field sends no props back to it", async () => {
    const root = await mount(<input id="un" defaultValue="d" />);
    const field = nodeById("un");

    expect(propsSentAfter(field, () => typeInto(field, "typed"))).toEqual([]);
    act(() => root.unmount());
  });

  test("a controlled field shows the state its onChange sets, not the typed text", async () => {
    function Controlled() {
      const [value, setValue] = useState("c");

      return <input id="ctl" value={value} onChange={(e: {value: string}) => setValue(e.value.toUpperCase())} />;
    }

    const root = await mount(<Controlled />);
    typeInto(nodeById("ctl"), "cx");

    expect(hostProps(nodeById("ctl").hostHandle).value).toBe("CX");
    act(() => root.unmount());
  });
});
