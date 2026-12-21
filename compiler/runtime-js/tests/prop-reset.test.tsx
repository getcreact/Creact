/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, type ReactNode, useState} from "react";

import {shallowDiff} from "../src/reconciler/host-props.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {createTestRoot} from "./support/render.js";

installJsonHostPerTest();

describe("shallowDiff", () => {
  test("a key that becomes undefined is sent as null", () => {
    expect(shallowDiff({placeholder: "a"}, {placeholder: undefined})).toEqual({placeholder: null});
  });

  test.each([
    ["an absent key that becomes undefined", {}, {placeholder: undefined}],
    ["an undefined key that becomes absent", {placeholder: undefined}, {}],
  ])("%s is no change", (_, before, after) => {
    expect(shallowDiff(before, after)).toBeNull();
  });

  test("a key the new props inherit from Object.prototype still counts as removed", () => {
    expect(shallowDiff({constructor: 1}, {})).toEqual({constructor: null});
  });
});

describe("a prop set back to undefined", () => {
  async function mountToggle(render: (on: boolean) => ReactNode) {
    let set: (on: boolean) => void = () => {};
    function Toggle() {
      const [on, setOn] = useState(true);
      set = setOn;

      return render(on);
    }
    const root = await createTestRoot();
    await act(async () => {
      root.render(<Toggle />);
    });

    return {root, turnOff: () => act(async () => set(false))};
  }

  test("clears a passthrough prop in the host", async () => {
    const {root, turnOff} = await mountToggle((on) => <textinput placeholder={on ? "name" : undefined} disabled={on ? true : undefined} />);
    const handle = engine.handleFor("textinput");

    await turnOff();

    expect(engine.lastPropsSentTo(handle)).toEqual({placeholder: null, disabled: null});

    act(() => root.unmount());
  });

  test("clears an inline style in the host", async () => {
    const {root, turnOff} = await mountToggle((on) => <box style={{width: on ? 40 : undefined}} />);
    const handle = engine.handleFor("box");

    await turnOff();

    expect(engine.lastPropsSentTo(handle)).toEqual({width: null});

    act(() => root.unmount());
  });
});
