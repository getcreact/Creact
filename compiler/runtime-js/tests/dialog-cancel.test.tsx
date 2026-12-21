/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, createElement} from "react";

import {attached, backdropHandle, elementRef, pressEscape, settle} from "./support/dialog.js";
import {handleOf, hostProps, send} from "./support/elements.js";
import {recordFocusPerTest} from "./support/focus-recorder.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();
const focused = recordFocusPerTest();

describe("Escape on a modal dialog", () => {
  let events: string[];

  async function openFromButton() {
    events = [];
    const ref = elementRef();
    const root = await mount(
      <box>
        {createElement("button", {testID: "opener"}, "open")}
        {createElement(
          "dialog",
          {
            testID: "dlg",
            ref,
            onCancel: (e: {type: string}) => events.push(e.type),
            onClose: (e: {type: string}) => events.push(e.type),
          },
          createElement("button", {testID: "ok"}, "OK"),
        )}
      </box>,
    );
    send(handleOf("testID", "opener"), {type: "focus"});
    act(() => attached(ref).showModal());
    send(handleOf("testID", "ok"), {type: "focus"});

    return {unmount: () => act(() => root.unmount())};
  }

  test("fires cancel, then close", async () => {
    const {unmount} = await openFromButton();

    pressEscape(handleOf("testID", "ok"));
    await settle();

    expect(events).toEqual(["cancel", "close"]);
    unmount();
  });

  test("hides the dialog and takes it out of the top layer", async () => {
    const {unmount} = await openFromButton();

    pressEscape(handleOf("testID", "ok"));
    await settle();

    const dialog = hostProps(handleOf("testID", "dlg"));
    expect(dialog.display).toBe("none");
    expect(dialog.__crTopLayer).toBeUndefined();
    expect(dialog.__crModal).toBeUndefined();
    unmount();
  });

  test("destroys the backdrop", async () => {
    const {unmount} = await openFromButton();
    const backdrop = backdropHandle();

    pressEscape(handleOf("testID", "ok"));
    await settle();

    expect(engine.liveHandles().has(backdrop)).toBe(false);
    unmount();
  });

  test("gives focus back to the element focused before opening", async () => {
    const {unmount} = await openFromButton();

    pressEscape(handleOf("testID", "ok"));
    await settle();

    expect(focused.at(-1)).toBe(handleOf("testID", "opener"));
    unmount();
  });

  test("closes only the topmost of nested modals", async () => {
    const outer = elementRef();
    const inner = elementRef();
    const root = await mount(
      <box>
        {createElement("dialog", {testID: "a", ref: outer}, createElement("button", {testID: "in-a"}))}
        {createElement("dialog", {testID: "b", ref: inner}, createElement("button", {testID: "in-b"}))}
      </box>,
    );
    act(() => attached(outer).showModal());
    act(() => attached(inner).showModal());

    pressEscape(handleOf("testID", "in-b"));
    await settle();

    expect(attached(inner).open).toBe(false);
    expect(attached(outer).open).toBe(true);
    act(() => root.unmount());
  });
});

describe("preventing the cancel", () => {
  let cancels: number;

  async function openWithPreventedCancel() {
    cancels = 0;
    const ref = elementRef();
    const root = await mount(
      createElement(
        "dialog",
        {
          ref,
          onCancel: (e: {preventDefault(): void}) => {
            cancels++;
            e.preventDefault();
          },
        },
        createElement("button", {
          testID: "ok",
          onKeyDown: (e: {key: string; preventDefault(): void}) => {
            if (e.key === "Escape" && cancels > 0) e.preventDefault();
          },
        }),
      ),
    );
    act(() => attached(ref).showModal());

    return {dialog: attached(ref), unmount: () => act(() => root.unmount())};
  }

  test("a prevented cancel keeps the dialog open", async () => {
    const {dialog, unmount} = await openWithPreventedCancel();

    pressEscape(handleOf("testID", "ok"));

    expect(cancels).toBe(1);
    expect(dialog.open).toBe(true);
    unmount();
  });

  test("a prevented Escape keyDown never fires cancel", async () => {
    const {dialog, unmount} = await openWithPreventedCancel();
    pressEscape(handleOf("testID", "ok"));

    pressEscape(handleOf("testID", "ok"));

    expect(cancels).toBe(1);
    expect(dialog.open).toBe(true);
    unmount();
  });
});

describe("requestClose", () => {
  test("fires cancel, then close, and hides the dialog", async () => {
    const events: string[] = [];
    const ref = elementRef();
    const root = await mount(
      createElement("dialog", {
        testID: "dlg",
        ref,
        onCancel: () => events.push("cancel"),
        onClose: () => events.push("close"),
      }),
    );
    act(() => attached(ref).show());

    act(() => attached(ref).requestClose());
    await settle();

    expect(events).toEqual(["cancel", "close"]);
    expect(hostProps(handleOf("testID", "dlg")).display).toBe("none");
    act(() => root.unmount());
  });
});
