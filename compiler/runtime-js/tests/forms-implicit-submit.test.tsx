/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {key, nodeById} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

type SyntheticClick = {
  type: string;
  target: unknown;
  srcElement: unknown;
  returnValue: boolean;
  nativeEvent: {type: string};
  preventDefault(): void;
  stopImmediatePropagation(): void;
  isImmediatePropagationStopped(): boolean;
};

describe("Enter submits a form implicitly", () => {
  test("Enter in a single-line field clicks the default button, then submits", async () => {
    const events: string[] = [];
    const root = await mount(
      <form onSubmit={() => events.push("submit")}>
        <input id="field" />
        <button id="go" onClick={() => events.push("click")}>
          Go
        </button>
      </form>,
    );

    key(nodeById("field"), "Enter");

    expect(events).toEqual(["click", "submit"]);
    act(() => root.unmount());
  });

  test("the click Enter synthesizes on the default button is a full synthetic event", async () => {
    const seen: unknown[] = [];
    let submits = 0;
    const root = await mount(
      <form onSubmit={() => submits++}>
        <input id="field" />
        <button
          id="go"
          onClick={(pointer) => {
            const e = pointer as unknown as SyntheticClick;
            e.preventDefault();
            e.stopImmediatePropagation();
            seen.push(e.type, e.nativeEvent.type, e.srcElement === e.target, e.returnValue, e.isImmediatePropagationStopped());
          }}
        >
          Go
        </button>
      </form>,
    );

    key(nodeById("field"), "Enter");

    expect(seen).toEqual(["click", "click", true, false, true]);
    expect(submits).toBe(0);
    act(() => root.unmount());
  });

  test("Enter submits a form with one field and no button", async () => {
    let submits = 0;
    const root = await mount(
      <form onSubmit={() => submits++}>
        <input id="only" />
      </form>,
    );

    key(nodeById("only"), "Enter");

    expect(submits).toBe(1);
    act(() => root.unmount());
  });

  test("Enter does not submit a form with two fields and no button", async () => {
    let submits = 0;
    const root = await mount(
      <form onSubmit={() => submits++}>
        <input id="first" />
        <input id="second" />
      </form>,
    );

    key(nodeById("first"), "Enter");

    expect(submits).toBe(0);
    act(() => root.unmount());
  });

  test.each(["Enter", "Return"])("%s in a textarea does not submit", async (keyName) => {
    let submits = 0;
    const root = await mount(
      <form onSubmit={() => submits++}>
        <textarea id="area" />
        <button>Go</button>
      </form>,
    );

    key(nodeById("area"), keyName);

    expect(submits).toBe(0);
    act(() => root.unmount());
  });

  test("a prevented Enter keydown does not submit", async () => {
    let submits = 0;
    const root = await mount(
      <form onSubmit={() => submits++}>
        <input id="blocked" onKeyDown={(e: {preventDefault(): void}) => e.preventDefault()} />
        <button>Go</button>
      </form>,
    );

    key(nodeById("blocked"), "Enter");

    expect(submits).toBe(0);
    act(() => root.unmount());
  });
});
