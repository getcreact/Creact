/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {click, nodeById, typeInto} from "./support/elements.js";
import {recordFocusPerTest} from "./support/focus-recorder.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();
const focused = recordFocusPerTest();

type Submit = {submitter: {name?: string} | null};

async function submitsAfterClicking(buttonType: string): Promise<number> {
  let submits = 0;
  const root = await mount(
    <form onSubmit={() => submits++}>
      <button id="go" type={buttonType}>
        Go
      </button>
    </form>,
  );

  click(nodeById("go"));
  act(() => root.unmount());

  return submits;
}

describe("form submission by button", () => {
  test("a submit button submits its form with itself as submitter", async () => {
    const submitters: (string | undefined)[] = [];
    const root = await mount(
      <form onSubmit={(e: Submit) => submitters.push(e.submitter?.name)}>
        <input id="field" name="q" />
        <button id="go" name="action" value="save">
          Go
        </button>
      </form>,
    );

    click(nodeById("go"));

    expect(submitters).toEqual(["action"]);
    act(() => root.unmount());
  });

  test.each(["button", "reset"])("a type=%s button does not submit", async (buttonType) => {
    expect(await submitsAfterClicking(buttonType)).toBe(0);
  });

  test.each(["", "menu", "SUBMIT"])("a button with type %p submits like one without a type", async (buttonType) => {
    expect(await submitsAfterClicking(buttonType)).toBe(1);
  });

  test("preventDefault in a click handler on the button cancels the submit", async () => {
    let submits = 0;
    const root = await mount(
      <form onSubmit={() => submits++}>
        <button id="go" onClick={(e: {preventDefault(): void}) => e.preventDefault()}>
          Go
        </button>
      </form>,
    );

    click(nodeById("go"));

    expect(submits).toBe(0);
    act(() => root.unmount());
  });

  test("a disabled button does not submit", async () => {
    let submits = 0;
    const root = await mount(
      <form onSubmit={() => submits++}>
        <button id="go" disabled>
          Go
        </button>
      </form>,
    );

    click(nodeById("go"));

    expect(submits).toBe(0);
    act(() => root.unmount());
  });
});

describe("required fields", () => {
  let submits: number;
  let invalid: number;

  async function mountRequiredForm() {
    submits = 0;
    invalid = 0;

    return mount(
      <form onSubmit={() => submits++}>
        <input id="name" required onInvalid={() => invalid++} />
        <button id="go">Go</button>
      </form>,
    );
  }

  test("an empty required field blocks submission and fires invalid", async () => {
    const root = await mountRequiredForm();

    click(nodeById("go"));

    expect(submits).toBe(0);
    expect(invalid).toBe(1);
    act(() => root.unmount());
  });

  test("an empty required field takes focus when submission is blocked", async () => {
    const root = await mountRequiredForm();

    click(nodeById("go"));

    expect(focused).toEqual([nodeById("name").hostHandle]);
    act(() => root.unmount());
  });

  test("filling a blocked required field lets the next submit through", async () => {
    const root = await mountRequiredForm();

    click(nodeById("go"));
    typeInto(nodeById("name"), "Ada");
    click(nodeById("go"));

    expect(submits).toBe(1);
    expect(invalid).toBe(1);
    act(() => root.unmount());
  });
});

describe("function actions", () => {
  test("a function action runs with the form's FormData", async () => {
    const seen: string[] = [];
    const root = await mount(
      <form action={(data: FormData) => void seen.push(String(data.get("q")))}>
        <input id="q" name="q" defaultValue="hello" />
        <button id="go">Go</button>
      </form>,
    );

    await act(async () => {
      click(nodeById("go"));
    });

    expect(seen).toEqual(["hello"]);
    act(() => root.unmount());
  });
});
