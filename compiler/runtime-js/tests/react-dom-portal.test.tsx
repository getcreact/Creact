/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useRef, useState} from "react";

import {creactDocument} from "../src/dom/document.js";
import {rootContainers} from "../src/dom/tree.js";
import {createPortal} from "../src/react-dom/index.js";
import {handleOf} from "./support/elements.js";
import {containerOf, hostNodeAt, parentOf, rootHandle} from "./support/host-tree-walk.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

describe("createPortal", () => {
  test("renders into the top layer by default, promoted above the app", async () => {
    function App() {
      return <box testID="app">{createPortal(<box testID="popup" />)}</box>;
    }

    const root = await mount(<App />);

    const popup = handleOf("testID", "popup");
    const container = containerOf(popup);
    expect(container).not.toBe(handleOf("testID", "app"));
    expect(parentOf(container)).toBe(rootHandle());
    expect(hostNodeAt(popup).props.__crTopLayer).toBeGreaterThan(0);

    act(() => root.unmount());
  });

  test("document.body-like targets (the root element) mean the top layer too", async () => {
    function App() {
      return (
        <box testID="app">
          <text>x</text>
          {createPortal(<box testID="popup" />, creactDocument.body)}
        </box>
      );
    }

    const root = await mount(<App />);
    const container = containerOf(handleOf("testID", "popup"));
    expect(container).not.toBe(rootHandle());
    expect(parentOf(container)).toBe(rootHandle());
    act(() => root.unmount());
  });

  test("renders into an element given by ref, and cleans up on unmount", async () => {
    let show: (on: boolean) => void = () => {};
    function App() {
      const [target, setTarget] = useState<unknown>(null);
      const [on, setOn] = useState(true);
      show = setOn;

      return (
        <box>
          <box testID="target" ref={setTarget} />
          <box testID="owner">{target && on ? createPortal(<box testID="inside" />, target, "k") : null}</box>
        </box>
      );
    }

    const root = await mount(<App />);
    const inside = handleOf("testID", "inside");
    expect(parentOf(inside)).toBe(handleOf("testID", "target"));
    expect(hostNodeAt(inside).props.__crTopLayer).toBeUndefined();

    await act(async () => show(false));
    expect(engine.liveHandles().has(inside)).toBe(false);
    expect(hostNodeAt(handleOf("testID", "target")).children).toEqual([]);
    act(() => root.unmount());
  });

  test("unmounting a second root keeps the first root's top-layer portal", async () => {
    const first = await mount(<box>{createPortal(<box testID="popup" />)}</box>);
    const second = await mount(<box>{createPortal(<box testID="other" />)}</box>);
    const popup = handleOf("testID", "popup");
    const container = containerOf(popup);

    act(() => second.unmount());

    expect(engine.liveHandles().has(popup)).toBe(true);
    expect(engine.liveHandles().has(container)).toBe(true);
    expect(parentOf(container)).toBe(rootHandle());
    act(() => first.unmount());
  });

  test("a portal rendered after a second root exists goes to its own root's top layer", async () => {
    let show: (on: boolean) => void = () => {};
    function App() {
      const [on, setOn] = useState(false);
      show = setOn;

      return <box>{on ? createPortal(<box testID="popup" />) : null}</box>;
    }

    const first = await mount(<App />);
    const second = await mount(<box testID="second" />);
    await act(async () => show(true));
    act(() => second.unmount());

    const popup = handleOf("testID", "popup");
    expect(engine.liveHandles().has(popup)).toBe(true);
    expect(parentOf(containerOf(popup))).toBe(rootHandle());
    act(() => first.unmount());
  });

  test("a portal into another root's container goes to that root's top layer", async () => {
    let target: unknown = null;
    let show: (on: boolean) => void = () => {};
    function App() {
      const [on, setOn] = useState(false);
      show = setOn;

      return <box>{on ? createPortal(<box testID="popup" />, target) : null}</box>;
    }

    const first = await mount(<App />);
    const second = await mount(<box testID="second" />);
    const secondRoot = rootHandle(1);
    target = rootContainers().find((root) => root.hostHandle === secondRoot);
    await act(async () => show(true));

    expect(parentOf(containerOf(handleOf("testID", "popup")))).toBe(secondRoot);
    act(() => first.unmount());
    act(() => second.unmount());
  });

  test("top-layer portal content is removed and destroyed on unmount", async () => {
    let show: (on: boolean) => void = () => {};
    function App() {
      const [on, setOn] = useState(true);
      show = setOn;

      return <box>{on ? createPortal(<box testID="popup" />) : null}</box>;
    }

    const root = await mount(<App />);
    const popup = handleOf("testID", "popup");
    await act(async () => show(false));
    expect(engine.liveHandles().has(popup)).toBe(false);
    act(() => root.unmount());
  });
});

describe("portal + ref composition", () => {
  test("a portal target ref can be a CrElement from useRef", async () => {
    function App() {
      const ref = useRef<unknown>(null);
      const [ready, setReady] = useState(false);

      return (
        <box>
          <box
            testID="slot"
            ref={(el) => {
              ref.current = el;
              if (el && !ready) setReady(true);
            }}
          />
          {ready ? createPortal(<box testID="slotted" />, ref.current) : null}
        </box>
      );
    }

    const root = await mount(<App />);
    expect(parentOf(handleOf("testID", "slotted"))).toBe(handleOf("testID", "slot"));
    act(() => root.unmount());
  });
});
