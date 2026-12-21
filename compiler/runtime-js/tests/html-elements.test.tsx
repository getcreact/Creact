/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, createElement} from "react";

import type {CrPrimitiveType} from "../src/reconciler/types.js";
import {hostProps, nodeById} from "./support/elements.js";
import {recordFocusPerTest} from "./support/focus-recorder.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();
const focused = recordFocusPerTest();

describe("HTML tags created at runtime (library JSX)", () => {
  test.each<[string, CrPrimitiveType]>([
    ["div", "box"],
    ["input", "textinput"],
  ])("createElement(%p) creates a %p primitive", async (tag, primitive) => {
    const root = await mount(createElement(tag, {id: "created"}));

    expect(nodeById("created").type).toBe(primitive);
    act(() => root.unmount());
  });

  test.each<[string, Readonly<Record<string, unknown>>, string, unknown]>([
    ["input", {}, "__crTag", "input"],
    ["button", {}, "role", "button"],
    ["img", {src: "a.png"}, "asset", "a.png"],
    ["textarea", {}, "multiline", true],
  ])("createElement(%p) with %o sets %s to %p", async (tag, props, prop, expected) => {
    const root = await mount(createElement(tag, {id: "created", ...props}));

    expect(nodeById("created").rawProps[prop]).toBe(expected);
    act(() => root.unmount());
  });

  test("a button with its own role stays focusable", async () => {
    const root = await mount(createElement("button", {id: "tab", role: "tab"}, "Tab"));

    expect(nodeById("tab").rawProps.tabIndex).toBe(0);
    act(() => root.unmount());
  });

  test("hidden renders display none", async () => {
    const root = await mount(<div id="gone" hidden />);

    expect(hostProps(nodeById("gone").hostHandle).display).toBe("none");
    act(() => root.unmount());
  });

  test("autoFocus focuses the field on mount", async () => {
    const root = await mount(<input id="first" autoFocus />);
    await act(async () => {
      await Promise.resolve();
    });

    expect(focused).toEqual([nodeById("first").hostHandle]);
    act(() => root.unmount());
  });
});
