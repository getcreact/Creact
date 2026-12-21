/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {InputVerdict} from "../src/reconciler/event-types.js";
import type {CrKeyboardEvent} from "../src/reconciler/event-types.js";
import {engine, input, installJsonHostPerTest} from "./support/json-host.js";
import {createTestRoot} from "./support/render.js";

installJsonHostPerTest();

async function mountField(onKeyDown: (e: CrKeyboardEvent) => void): Promise<number> {
  const root = await createTestRoot();
  await act(async () => {
    root.render(<textinput onKeyDown={onKeyDown} />);
  });

  return engine.handleFor("textinput");
}

function pressTab(handle: number) {
  let verdict: ReturnType<typeof input.send>;
  act(() => {
    verdict = input.send(handle, {type: "keyDown", key: "Tab", code: "Tab", shift: false});
  });

  return verdict;
}

describe("key events report the handler's verdict to the host", () => {
  test("preventDefault() reports default-prevented to the host", async () => {
    const field = await mountField((e) => e.preventDefault());

    expect(pressTab(field)).toBe(InputVerdict.DefaultPrevented);
  });

  test("preventDefault() sets defaultPrevented on the event", async () => {
    let seen = false;
    const field = await mountField((e) => {
      e.preventDefault();
      seen = e.defaultPrevented;
    });
    pressTab(field);

    expect(seen).toBe(true);
  });

  test("stopPropagation() alone is not a prevented default", async () => {
    const field = await mountField((e) => e.stopPropagation());

    expect(pressTab(field)).toBe(InputVerdict.Stopped);
  });

  test("a handler that does neither leaves the default to the host", async () => {
    const field = await mountField(() => {});

    expect(pressTab(field)).toBe(0);
  });

  test("defaultPrevented starts false", async () => {
    let prevented: boolean | undefined;
    const field = await mountField((e) => {
      prevented = e.defaultPrevented;
    });
    pressTab(field);

    expect(prevented).toBe(false);
  });
});
