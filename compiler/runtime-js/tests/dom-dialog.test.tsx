/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrRoot} from "../src/reconciler/root.js";
import {ElementRef} from "./support/element-ref.js";
import {click, nodeById} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

let root: CrRoot | null = null;

beforeEach(() => {
  hostGlobals.__cr_native = {setFocus: () => {}};
});

afterEach(() => {
  if (root) act(() => root?.unmount());
  root = null;
});

describe("<form method=dialog>", () => {
  test("submitting closes the dialog with the submitter's value", async () => {
    const ref = new ElementRef();
    root = await mount(
      <dialog ref={ref}>
        <form method="dialog">
          <button id="cancel" value="cancel">
            Cancel
          </button>
          <button id="save" value="save">
            Save
          </button>
        </form>
      </dialog>,
    );
    act(() => ref.element.showModal());

    click(nodeById("save"));

    expect([ref.element.open, ref.element.returnValue]).toEqual([false, "save"]);
  });

  describe("formMethod on the submitter", () => {
    const ref = new ElementRef();
    let block: boolean;

    beforeEach(async () => {
      block = false;
      root = await mount(
        <dialog ref={ref}>
          <form
            onSubmit={(e: {preventDefault(): void}) => {
              if (block) e.preventDefault();
            }}
          >
            <button id="plain">Plain</button>
            <button id="done" formMethod="dialog" value="done">
              Done
            </button>
          </form>
        </dialog>,
      );
      act(() => ref.element.showModal());
    });

    test("closes the dialog with the submitter's value", async () => {
      click(nodeById("done"));

      expect([ref.element.open, ref.element.returnValue]).toEqual([false, "done"]);
    });

    test("a submitter without it leaves the dialog open", async () => {
      click(nodeById("plain"));

      expect(ref.element.open).toBe(true);
    });

    test("a prevented submit keeps the dialog open", async () => {
      block = true;
      click(nodeById("done"));

      expect(ref.element.open).toBe(true);
    });
  });
});

describe("<dialog> refs", () => {
  const ref = new ElementRef();
  let closes: string[];
  let blockCancel: boolean;

  beforeEach(async () => {
    closes = [];
    blockCancel = false;
    root = await mount(
      <dialog
        ref={ref}
        onClose={() => closes.push(ref.element.returnValue)}
        onCancel={(e: {preventDefault(): void}) => {
          if (blockCancel) e.preventDefault();
        }}
      >
        <button id="ok">OK</button>
      </dialog>,
    );
  });

  test("a new dialog is closed with an empty returnValue", () => {
    expect([ref.element.open, ref.element.returnValue]).toEqual([false, ""]);
  });

  test("showModal opens it", () => {
    act(() => ref.element.showModal());

    expect(ref.element.open).toBe(true);
  });

  test("show() on a modal dialog throws", () => {
    act(() => ref.element.showModal());

    expect(() => ref.element.show()).toThrow();
  });

  test("close(value) closes it and sets returnValue", () => {
    act(() => ref.element.showModal());
    act(() => ref.element.close("saved"));

    expect([ref.element.open, ref.element.returnValue]).toEqual([false, "saved"]);
  });

  test("onClose runs after returnValue is set", async () => {
    act(() => ref.element.showModal());
    act(() => ref.element.close("saved"));
    await act(async () => {});

    expect(closes).toEqual(["saved"]);
  });

  test("returnValue can be assigned", () => {
    ref.element.returnValue = "reset";

    expect(ref.element.returnValue).toBe("reset");
  });

  test("show() opens it non-modal", () => {
    act(() => ref.element.show());

    expect(ref.element.open).toBe(true);
  });

  test("requestClose() respects a prevented cancel", () => {
    blockCancel = true;
    act(() => ref.element.show());
    act(() => ref.element.requestClose("no"));

    expect(ref.element.open).toBe(true);
  });

  test("requestClose() closes it with the value when cancel is allowed", () => {
    act(() => ref.element.show());
    act(() => ref.element.requestClose("yes"));

    expect([ref.element.open, ref.element.returnValue]).toEqual([false, "yes"]);
  });
});

describe("<dialog open>", () => {
  test("open follows the open prop", async () => {
    const ref = new ElementRef();
    root = await mount(<dialog ref={ref} open />);

    expect(ref.element.open).toBe(true);
  });
});
