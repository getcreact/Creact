/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import {ElementRef} from "./support/element-ref.js";
import {click, key, nodeById} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

let log: string[];

beforeEach(() => {
  log = [];
  hostGlobals.__cr_native = {setFocus: () => {}};
});

function note(entry: string): () => void {
  return () => void log.push(entry);
}

async function settle(): Promise<void> {
  await act(async () => {});
}

describe("capture handlers of events creact dispatches from JS", () => {
  test("onSubmitCapture runs on the way down before onSubmit bubbles up", async () => {
    const root = await mount(
      <div onSubmitCapture={note("outer-capture")} onSubmit={note("outer")}>
        <form onSubmitCapture={note("form-capture")} onSubmit={note("form")}>
          <button id="go">Go</button>
        </form>
      </div>,
    );

    click(nodeById("go"));

    expect(log).toEqual(["outer-capture", "form-capture", "form", "outer"]);
    act(() => root.unmount());
  });

  test("onResetCapture runs before onReset", async () => {
    const form = new ElementRef();
    const root = await mount(
      <div onResetCapture={note("outer-capture")} onReset={note("outer")}>
        <form ref={form} onResetCapture={note("form-capture")} onReset={note("form")} />
      </div>,
    );

    act(() => form.element.reset());

    expect(log).toEqual(["outer-capture", "form-capture", "form", "outer"]);
    act(() => root.unmount());
  });

  test("onInvalidCapture runs on ancestors although invalid does not bubble", async () => {
    const form = new ElementRef();
    const root = await mount(
      <form ref={form} onInvalidCapture={note("form-capture")} onInvalid={note("form")}>
        <input required onInvalidCapture={note("input-capture")} onInvalid={note("input")} />
      </form>,
    );

    act(() => form.element.requestSubmit());

    expect(log).toEqual(["form-capture", "input-capture", "input"]);
    act(() => root.unmount());
  });

  test("a keyboard toggled checkbox runs the click, input and change capture handlers", async () => {
    const root = await mount(
      <div onClickCapture={note("click-capture")} onInputCapture={note("input-capture")} onChangeCapture={note("change-capture")}>
        <input id="box" type="checkbox" onClick={note("click")} onInput={note("input")} onChange={note("change")} />
      </div>,
    );

    key(nodeById("box"), " ");

    expect(log).toEqual(["click-capture", "click", "input-capture", "input", "change-capture", "change"]);
    act(() => root.unmount());
  });

  test("onCancelCapture and onCloseCapture run on the dialog's ancestors", async () => {
    const dialog = new ElementRef();
    const root = await mount(
      <div onCancelCapture={note("cancel-capture")} onCloseCapture={note("close-capture")} onClose={note("outer-close")}>
        <dialog ref={dialog} onCancel={note("cancel")} onClose={note("close")} />
      </div>,
    );

    act(() => dialog.element.show());
    act(() => dialog.element.requestClose("done"));
    await settle();

    expect(log).toEqual(["cancel-capture", "cancel", "close-capture", "close"]);
    act(() => root.unmount());
  });

  test("onToggleCapture runs on the details' ancestors", async () => {
    const root = await mount(
      <div onToggleCapture={note("outer-capture")}>
        <details onToggleCapture={note("details-capture")} onToggle={note("details")}>
          <summary id="summary">More</summary>
        </details>
      </div>,
    );

    click(nodeById("summary"));
    await settle();

    expect(log).toEqual(["outer-capture", "details-capture", "details"]);
    act(() => root.unmount());
  });

  test("stopPropagation in a capture handler keeps the event from the target", async () => {
    const root = await mount(
      <div onSubmitCapture={(e: {stopPropagation(): void}) => e.stopPropagation()}>
        <form onSubmitCapture={note("form-capture")} onSubmit={note("form")}>
          <button id="go">Go</button>
        </form>
      </div>,
    );

    click(nodeById("go"));

    expect(log).toEqual([]);
    act(() => root.unmount());
  });

  test("capture handlers see the capturing phase and the target sees at-target", async () => {
    const phases: number[] = [];
    const phase = (e: {eventPhase: number}) => void phases.push(e.eventPhase);
    const root = await mount(
      <div onSubmitCapture={phase} onSubmit={phase}>
        <form onSubmitCapture={phase} onSubmit={phase}>
          <button id="go">Go</button>
        </form>
      </div>,
    );

    click(nodeById("go"));

    expect(phases).toEqual([1, 2, 2, 3]);
    act(() => root.unmount());
  });
});
