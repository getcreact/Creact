/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, type ReactNode, startTransition, useEffect, useLayoutEffect, useState} from "react";

import {installEventListenerShim} from "../src/globals/event-listeners.js";
import type {CrMutableGlobal} from "../src/globals/types.js";
import {FakeInput} from "./support/input.js";

import {engine, hostDispatcher, input, installJsonHostPerTest, outsideAct} from "./support/json-host.js";
import {createTestRoot} from "./support/render.js";

installJsonHostPerTest();

describe("host config scheduling", () => {
  test("the host transition status is readable during render (useFormStatus)", async () => {
    const root = await createTestRoot();
    const seen: unknown[] = [];

    function Status(): ReactNode {
      seen.push(hostDispatcher().useHostTransitionStatus());

      return <box />;
    }

    await act(async () => {
      root.render(<Status />);
    });

    expect(seen.at(-1)).toMatchObject({pending: false});

    act(() => root.unmount());
  });

  test("state set from a key handler commits before the next macrotask", async () => {
    const root = await createTestRoot();

    function Field(): ReactNode {
      const [value, setValue] = useState("");

      return <textinput value={value} onKeyDown={(e) => setValue(value + e.key)} />;
    }

    await act(async () => {
      root.render(<Field />);
    });
    const field = engine.handleFor("textinput");

    await outsideAct(async () => {
      input.send(field, {type: "keyDown", key: "a", code: "KeyA"});
      await Promise.resolve();
      await Promise.resolve();
    });

    expect(engine.propsSentTo(field)).toContainEqual({value: "a"});

    act(() => root.unmount());
  });

  test("state set from a window keydown listener commits before the next macrotask", async () => {
    const keys = new FakeInput();
    const g = {window: {}, __cr_input: keys} as unknown as CrMutableGlobal;
    installEventListenerShim(g);
    const win = g.window as {addEventListener(type: string, fn: (e: {key: string}) => void): void};
    const root = await createTestRoot();

    function Echo(): ReactNode {
      const [key, setKey] = useState("");
      useEffect(() => win.addEventListener("keydown", (e) => setKey(e.key)), []);

      return <text>{key}</text>;
    }

    await act(async () => {
      root.render(<Echo />);
    });
    const label = engine.handleFor("text");

    await outsideAct(async () => {
      keys.send(0, {type: "keyDown", key: "a", code: "KeyA"});
      await Promise.resolve();
      await Promise.resolve();
    });

    expect(engine.propsSentTo(label)).toContainEqual({text: "a"});

    act(() => root.unmount());
  });

  test("a transition update scheduled outside act commits", async () => {
    const root = await createTestRoot();
    let setLabel: (v: string) => void = () => {};
    let markCommitted: (label: string) => void = () => {};
    const afterCommitted = new Promise<void>((resolve) => {
      markCommitted = (label) => {
        if (label === "after") resolve();
      };
    });

    function Label(): ReactNode {
      const [label, set] = useState("before");
      setLabel = set;
      useLayoutEffect(() => markCommitted(label), [label]);

      return <box id={label} />;
    }

    await act(async () => {
      root.render(<Label />);
    });
    const box = engine.handleFor("box");

    const errors: unknown[] = [];
    await outsideAct(async () => {
      const logError = console.error;
      console.error = (...args: unknown[]) => errors.push(args);
      try {
        startTransition(() => setLabel("after"));
        await afterCommitted;
      } finally {
        console.error = logError;
      }
    });

    expect(errors).toEqual([]);
    expect(engine.propsSentTo(box)).toContainEqual({id: "after"});

    act(() => root.unmount());
  });
});
