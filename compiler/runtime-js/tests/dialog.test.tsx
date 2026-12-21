/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, createElement, useState} from "react";

import {attached, backdropHandle, elementRef, settle} from "./support/dialog.js";
import {handleOf, hostProps} from "./support/elements.js";
import {recordFocusPerTest} from "./support/focus-recorder.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();
const focused = recordFocusPerTest();

function dialogProps(): Record<string, unknown> {
  return hostProps(handleOf("testID", "dlg"));
}

describe("<dialog> open prop", () => {
  let setOpen: (open: boolean) => void = () => {};

  function App() {
    const [open, set] = useState(false);
    setOpen = set;

    return createElement("dialog", {testID: "dlg", open}, createElement("text", null, "hi"));
  }

  test("a closed dialog is display: none", async () => {
    const root = await mount(<App />);

    expect(dialogProps().display).toBe("none");
    act(() => root.unmount());
  });

  test("the open prop shows it in place, outside the top layer", async () => {
    const root = await mount(<App />);

    await act(async () => setOpen(true));

    expect(dialogProps().display).not.toBe("none");
    expect(dialogProps().__crTopLayer).toBeUndefined();
    act(() => root.unmount());
  });

  test("clearing the open prop hides it again", async () => {
    const root = await mount(<App />);
    await act(async () => setOpen(true));

    await act(async () => setOpen(false));

    expect(dialogProps().display).toBe("none");
    act(() => root.unmount());
  });
});

describe("showModal", () => {
  async function mountDialogWithButton() {
    const ref = elementRef();
    const root = await mount(<box>{createElement("dialog", {testID: "dlg", ref}, createElement("text", null, "title"), createElement("button", {testID: "ok"}, "OK"))}</box>);
    act(() => attached(ref).showModal());

    return {dialog: attached(ref), unmount: () => act(() => root.unmount())};
  }

  test("shows the dialog as an open modal in the top layer", async () => {
    const {dialog, unmount} = await mountDialogWithButton();

    expect(dialogProps().display).not.toBe("none");
    expect(dialogProps().__crModal).toBe(true);
    expect(dialogProps().__crTopLayer).toBeGreaterThan(0);
    expect(dialog.open).toBe(true);
    unmount();
  });

  test("puts a backdrop just below the dialog in the top layer", async () => {
    const {unmount} = await mountDialogWithButton();

    expect(hostProps(backdropHandle()).__crTopLayer as number).toBeLessThan(dialogProps().__crTopLayer as number);
    unmount();
  });

  test("focuses the first focusable element inside", async () => {
    const {unmount} = await mountDialogWithButton();

    expect(focused).toEqual([handleOf("testID", "ok")]);
    unmount();
  });

  test("calling showModal again on an open modal is allowed", async () => {
    const {dialog, unmount} = await mountDialogWithButton();

    act(() => dialog.showModal());

    expect(dialog.open).toBe(true);
    unmount();
  });

  test("show() on an open modal throws", async () => {
    const {dialog, unmount} = await mountDialogWithButton();

    expect(() => dialog.show()).toThrow();
    unmount();
  });

  test("a dialog with nothing focusable takes focus itself", async () => {
    const ref = elementRef();
    const root = await mount(createElement("dialog", {testID: "dlg", ref}, createElement("text", null, "x")));

    act(() => attached(ref).showModal());

    expect(focused).toEqual([handleOf("testID", "dlg")]);
    expect(dialogProps().tabIndex).toBe(-1);
    act(() => root.unmount());
  });

  test("autoFocus inside the dialog wins over the first focusable element", async () => {
    const ref = elementRef();
    const root = await mount(createElement("dialog", {ref}, createElement("button", {testID: "first"}, "A"), createElement("textinput", {testID: "auto", autoFocus: true})));
    const focusedBeforeOpen = focused.length;

    act(() => attached(ref).showModal());

    expect(focused.slice(focusedBeforeOpen)).toEqual([handleOf("testID", "auto")]);
    act(() => root.unmount());
  });

  test("showModal() on a non-dialog element throws a TypeError", async () => {
    const ref = elementRef();
    const root = await mount(createElement("box", {ref}));

    expect(() => attached(ref).showModal()).toThrow(TypeError);
    act(() => root.unmount());
  });
});

describe("show and close", () => {
  test("show() opens the dialog in place, outside the top layer", async () => {
    const ref = elementRef();
    const root = await mount(createElement("dialog", {testID: "dlg", ref}));

    act(() => attached(ref).show());

    expect(dialogProps().display).not.toBe("none");
    expect(dialogProps().__crTopLayer).toBeUndefined();
    act(() => root.unmount());
  });

  test("returnValue starts empty", async () => {
    const ref = elementRef();
    const root = await mount(createElement("dialog", {ref}));
    act(() => attached(ref).showModal());

    expect(attached(ref).returnValue).toBe("");
    act(() => root.unmount());
  });

  test("close(returnValue) closes at once and fires close after the change", async () => {
    const ref = elementRef();
    let seenInClose: unknown = null;
    const root = await mount(
      createElement("dialog", {
        ref,
        onClose: () => {
          seenInClose = [attached(ref).open, attached(ref).returnValue];
        },
      }),
    );
    act(() => attached(ref).showModal());

    act(() => attached(ref).close("confirm"));
    expect(attached(ref).open).toBe(false);
    await settle();

    expect(seenInClose).toEqual([false, "confirm"]);
    act(() => root.unmount());
  });
});
