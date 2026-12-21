/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import {isStopped} from "../src/reconciler/input-verdict.js";
import {hostGlobals} from "./support/globals.js";
import {rootHandle} from "./support/host-tree-walk.js";
import {engine, input, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

let focused: number[];

beforeEach(() => {
  focused = [];
  hostGlobals.__cr_native = {setFocus: (handle: number) => void focused.push(handle)};
});

const labelFor = (id: string): object => ({htmlFor: id});

function handleWithProp(key: string, value: unknown): number {
  const call = engine.callsOf("createPrimitive").find((c) => JSON.parse(String(c.args[1]) || "{}")[key] === value);
  if (call) return call.args[2] as number;

  const set = engine.callsOf("setProps").find((c) => JSON.parse(String(c.args[1]))[key] === value);
  if (!set) throw new Error(`no node has ${key}=${String(value)}`);

  return set.args[0] as number;
}

function click(handle: number): void {
  act(() => {
    input.send(handle, {type: "click", x: 0, y: 0, localX: 0, localY: 0, tw: 1, th: 1, button: 0});
  });
}

function bubble(path: number[], type: string): void {
  act(() => {
    for (const handle of path) {
      if (isStopped(input.send(handle, {type, x: 0, y: 0, localX: 0, localY: 0, tw: 1, th: 1, button: 0}))) {
        return;
      }
    }
  });
}

describe("labels focus their control", () => {
  test("a label with htmlFor focuses the element with that id", async () => {
    const root = await mount(
      <box>
        <box {...labelFor("name")} testID="label">
          <text>click this label</text>
        </box>
        <textinput id="name" />
      </box>,
    );

    click(handleWithProp("testID", "label"));

    expect(focused).toEqual([engine.handleFor("textinput")]);
    act(() => root.unmount());
  });

  test("a wrapping label focuses its first text input", async () => {
    const root = await mount(
      <box role="label" testID="label">
        <text>click this text</text>
        <textinput placeholder="first" />
        <textinput placeholder="second" />
      </box>,
    );

    click(handleWithProp("testID", "label"));

    expect(focused).toEqual([handleWithProp("placeholder", "first")]);
    act(() => root.unmount());
  });

  test("a click that already focused a control inside the label keeps it", async () => {
    const root = await mount(
      <box role="label" testID="label">
        <textinput placeholder="first" />
        <textinput placeholder="second" />
      </box>,
    );
    const second = handleWithProp("placeholder", "second");
    input.send(second, {type: "focus"});

    click(handleWithProp("testID", "label"));

    expect(focused).toEqual([]);
    act(() => root.unmount());
  });

  test("re-pressing an already focused control inside the label keeps focus on it", async () => {
    const root = await mount(
      <box role="label" testID="label">
        <textinput placeholder="first" />
        <textinput placeholder="second" />
      </box>,
    );
    const second = handleWithProp("placeholder", "second");
    const path = [second, handleWithProp("testID", "label"), rootHandle()];
    input.send(second, {type: "focus"});

    for (const type of ["pointerDown", "pointerUp", "click"]) bubble(path, type);

    expect(focused).toEqual([]);
    act(() => root.unmount());
  });

  test("a label whose htmlFor names no element moves no focus", async () => {
    const root = await mount(<box {...labelFor("missing")} testID="orphan" />);

    click(handleWithProp("testID", "orphan"));

    expect(focused).toEqual([]);
    act(() => root.unmount());
  });

  test("a wrapping label skips a disabled control", async () => {
    const root = await mount(
      <box role="label" testID="label">
        <textinput placeholder="off" disabled />
        <textinput placeholder="on" />
      </box>,
    );

    click(handleWithProp("testID", "label"));

    expect(focused).toEqual([handleWithProp("placeholder", "on")]);
    act(() => root.unmount());
  });

  test("a plain box does not move focus on click", async () => {
    const root = await mount(
      <box testID="plain">
        <textinput />
      </box>,
    );

    click(handleWithProp("testID", "plain"));

    expect(focused).toEqual([]);
    act(() => root.unmount());
  });
});
