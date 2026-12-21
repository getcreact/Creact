/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, createElement, type ReactElement} from "react";

import type {CrElement} from "../src/dom/element.js";
import {click, nodeById, typeInto} from "./support/elements.js";
import {recordFocusPerTest} from "./support/focus-recorder.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {mountValidatedForm, validityOf} from "./support/validated-form.js";

installJsonHostPerTest();
const focused = recordFocusPerTest();

describe("required radio groups", () => {
  const sizes = (
    <>
      <input id="a" type="radio" name="size" value="s" required />
      <input id="b" type="radio" name="size" value="l" />
    </>
  );

  test("an unchecked group is missing on every radio, with the radio message", async () => {
    const {root, control} = await mountValidatedForm(sizes);

    expect(validityOf(control("b")).valueMissing).toBe(true);
    expect(control("b").validationMessage).toBe("Please select one of these options.");
    act(() => root.unmount());
  });

  test("checking any radio makes the whole group valid", async () => {
    const {root, control} = await mountValidatedForm(sizes);

    click(nodeById("b"));

    expect(validityOf(control("a")).valid).toBe(true);
    expect(validityOf(control("b")).valid).toBe(true);
    act(() => root.unmount());
  });
});

describe("willValidate", () => {
  async function willValidate(element: ReactElement): Promise<boolean> {
    const {root, control} = await mountValidatedForm(element);
    const result = control("c").willValidate;
    act(() => root.unmount());

    return result;
  }

  test.each([
    ["disabled", {disabled: true}],
    ["readonly", {readOnly: true}],
    ["hidden", {type: "hidden"}],
  ])("is false for a %s required input", async (_, props) => {
    expect(await willValidate(createElement("input", {id: "c", required: true, ...props}))).toBe(false);
  });

  test("is false for a required input inside a disabled fieldset", async () => {
    const fieldset = (
      <fieldset disabled>
        <input id="c" required />
      </fieldset>
    );

    expect(await willValidate(fieldset)).toBe(false);
  });

  test.each(["button", "reset"])("is false for a type=%s button", async (type) => {
    expect(await willValidate(createElement("button", {id: "c", type}, "b"))).toBe(false);
  });

  test.each([
    ["without a type", {}],
    ["with an empty type", {type: ""}],
    ["with an unknown type", {type: "menu"}],
  ])("is true for a button %s, which acts as submit", async (_, props) => {
    expect(await willValidate(createElement("button", {id: "c", ...props}, "b"))).toBe(true);
  });

  test("a form whose required controls are all barred from validation is valid", async () => {
    const {root, form} = await mountValidatedForm(
      <>
        <input id="off" required disabled />
        <input id="ro" required readOnly />
        <input id="hid" type="hidden" required />
        <fieldset disabled>
          <input id="inner" required />
        </fieldset>
      </>,
    );

    expect(form.checkValidity()).toBe(true);
    act(() => root.unmount());
  });
});

describe("custom validity", () => {
  test("setCustomValidity makes the control invalid with that message", async () => {
    const {root, control} = await mountValidatedForm(<input id="f" />);
    control("f").setCustomValidity("Taken");

    expect(validityOf(control("f")).customError).toBe(true);
    expect(control("f").validationMessage).toBe("Taken");
    act(() => root.unmount());
  });

  test("clearing the custom message makes the control valid again", async () => {
    const {root, control} = await mountValidatedForm(<input id="f" />);
    control("f").setCustomValidity("Taken");
    control("f").setCustomValidity("");

    expect(validityOf(control("f")).valid).toBe(true);
    act(() => root.unmount());
  });

  test("an element that is not a listed control has no validity and checks as valid", async () => {
    const ref = {current: null as CrElement | null};
    const root = await mount(<div ref={ref} />);

    expect(ref.current?.validity).toBeUndefined();
    expect(ref.current?.checkValidity()).toBe(true);
    act(() => root.unmount());
  });
});

describe("checking and reporting", () => {
  async function mountEmailForm(onSubmit: () => void) {
    return mount(
      <form onSubmit={onSubmit}>
        <input id="mail" type="email" defaultValue="nope" />
        <button id="go">Go</button>
      </form>,
    );
  }

  test("a type mismatch blocks submission and focuses the field", async () => {
    let submits = 0;
    const root = await mountEmailForm(() => submits++);

    click(nodeById("go"));

    expect(submits).toBe(0);
    expect(focused).toEqual([nodeById("mail").hostHandle]);
    act(() => root.unmount());
  });

  test("fixing the mismatch lets the next submit through", async () => {
    let submits = 0;
    const root = await mountEmailForm(() => submits++);

    click(nodeById("go"));
    typeInto(nodeById("mail"), "a@b.c");
    click(nodeById("go"));

    expect(submits).toBe(1);
    act(() => root.unmount());
  });

  async function mountTwoInvalidFields(invalid: string[]) {
    return mountValidatedForm(
      <>
        <input id="a" required onInvalid={() => invalid.push("a")} />
        <input id="b" pattern="x" defaultValue="y" onInvalid={() => invalid.push("b")} />
      </>,
    );
  }

  test("checkValidity fires invalid on every failing control without focusing", async () => {
    const invalid: string[] = [];
    const {root, form} = await mountTwoInvalidFields(invalid);

    expect(form.checkValidity()).toBe(false);
    expect(invalid).toEqual(["a", "b"]);
    expect(focused).toEqual([]);
    act(() => root.unmount());
  });

  test("reportValidity on a control focuses it", async () => {
    const {root, control} = await mountTwoInvalidFields([]);

    expect(control("b").reportValidity()).toBe(false);
    expect(focused).toEqual([nodeById("b").hostHandle]);
    act(() => root.unmount());
  });

  test("a cancelled invalid event moves focus to the next invalid control", async () => {
    const {root, form} = await mountValidatedForm(
      <>
        <input id="a" required onInvalid={(e: {preventDefault(): void}) => e.preventDefault()} />
        <input id="b" required />
      </>,
    );

    expect(form.reportValidity()).toBe(false);
    expect(focused).toEqual([nodeById("b").hostHandle]);
    act(() => root.unmount());
  });
});
