/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrRoot} from "../src/reconciler/root.js";
import {formDataOf, requestSubmit, resetForm} from "../src/reconciler/forms-api.js";
import {ElementRef} from "./support/element-ref.js";
import {click, nodeById, typeInto} from "./support/elements.js";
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

describe("element.click()", () => {
  test("toggles a checkbox", async () => {
    const box = new ElementRef();
    root = await mount(<input ref={box} type="checkbox" />);
    act(() => box.element.click());

    expect(box.element.checked).toBe(true);
  });

  test("submits the form through a button", async () => {
    const button = new ElementRef();
    let submits = 0;
    root = await mount(
      <form onSubmit={() => submits++}>
        <button ref={button}>Go</button>
      </form>,
    );
    act(() => button.element.click());

    expect(submits).toBe(1);
  });

  test("a listener's preventDefault cancels the default action", async () => {
    const box = new ElementRef();
    root = await mount(<input ref={box} type="checkbox" />);
    box.element.addEventListener("click", (e) => e.preventDefault());
    act(() => box.element.click());

    expect(box.element.checked).toBe(false);
  });
});

describe("the exported form functions take refs", () => {
  const form = new ElementRef();
  const go = new ElementRef();
  let submits: number;

  beforeEach(async () => {
    submits = 0;
    root = await mount(
      <form ref={form} onSubmit={() => submits++}>
        <input id="title" name="title" defaultValue="Milk" />
        <button ref={go} name="via" value="go">
          Go
        </button>
      </form>,
    );
    typeInto(nodeById("title"), "Eggs");
  });

  test("formDataOf reads the live fields and the submitter", () => {
    expect([...formDataOf(form.current, go.current).entries()]).toEqual([
      ["title", "Eggs"],
      ["via", "go"],
    ]);
  });

  test("requestSubmit submits the form", () => {
    act(() => void requestSubmit(form.current));

    expect(submits).toBe(1);
  });

  test("resetForm restores the default values", () => {
    act(() => resetForm(form.current));

    expect(formDataOf(form.current).get("title")).toBe("Milk");
  });

  test("formDataOf rejects a ref to something other than a form", () => {
    expect(() => formDataOf(go.current)).toThrow(/<form>/);
  });
});

describe("<form> requestSubmit()", () => {
  const form = new ElementRef();
  const submitter = new ElementRef();
  let submits: ({name?: string} | null)[];
  let invalid: string[];

  beforeEach(async () => {
    submits = [];
    invalid = [];
    root = await mount(
      <form
        ref={form}
        onSubmit={(e: {submitter: {name?: string} | null; preventDefault(): void}) => {
          e.preventDefault();
          submits.push(e.submitter);
        }}
      >
        <input id="q" name="q" required onInvalid={() => invalid.push("q")} />
        <button ref={submitter} name="go">
          Go
        </button>
        <button id="plain" type="button">
          Plain
        </button>
      </form>,
    );
  });

  test("an empty required field blocks the submit and fires onInvalid", () => {
    act(() => form.element.requestSubmit());

    expect(submits).toEqual([]);
    expect(invalid).toEqual(["q"]);
  });

  test("a valid form fires onSubmit with a null submitter", async () => {
    typeInto(nodeById("q"), "hello");
    act(() => form.element.requestSubmit());

    expect(submits).toEqual([null]);
  });

  test("a given submit button becomes the event's submitter", async () => {
    typeInto(nodeById("q"), "hello");
    act(() => form.element.requestSubmit(submitter.current));

    expect(submits.map((s) => s?.name)).toEqual(["go"]);
  });

  test("a non-submit button as submitter throws a TypeError", () => {
    expect(() => form.element.requestSubmit(form.element.querySelector("#plain"))).toThrow(TypeError);
  });

  test("elements lists the form's controls in order", () => {
    expect(form.element.elements.map((e) => e.localName)).toEqual(["input", "button", "button"]);
  });
});

describe("<form> reset()", () => {
  const form = new ElementRef();
  const box = new ElementRef();
  const field = new ElementRef();
  let resets: number;

  beforeEach(async () => {
    resets = 0;
    root = await mount(
      <form ref={form} onReset={() => resets++}>
        <input id="name" ref={field} name="name" defaultValue="Ada" />
        <input id="box" ref={box} type="checkbox" defaultChecked />
      </form>,
    );
    typeInto(nodeById("name"), "Grace");
    click(nodeById("box"));
  });

  test("user edits change the live values", () => {
    expect([field.element.value, box.element.checked]).toEqual(["Grace", false]);
  });

  test("restores the default values", () => {
    act(() => form.element.reset());

    expect([field.element.value, box.element.checked]).toEqual(["Ada", true]);
  });

  test("fires onReset", () => {
    act(() => form.element.reset());

    expect(resets).toBe(1);
  });
});

describe("dialog and form methods on other elements", () => {
  const box = new ElementRef();

  beforeEach(async () => {
    root = await mount(<box ref={box} />);
  });

  test.each(["showModal", "close", "requestSubmit", "reset"] as const)("%s() throws a TypeError", (method) => {
    expect(() => box.element[method]()).toThrow(TypeError);
  });

  test("the dialog and form state reads as empty", () => {
    expect([box.element.open, box.element.returnValue, box.element.elements]).toEqual([false, "", []]);
  });
});
