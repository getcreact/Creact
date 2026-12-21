/** @jsxImportSource ../src */
import {afterEach, describe, expect, test} from "bun:test";
import {act, type ReactElement, useState} from "react";

import type {CrRoot} from "../src/reconciler/root.js";
import type {CrKeyboardEvent, CrTextChangeEvent, CrTextSelectEvent} from "../src/reconciler/event-types.js";
import {engine, input, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

type Change = {value: string; selectionStart: number; selectionEnd: number};

let root: CrRoot | null = null;

afterEach(() => {
  const mounted = root;
  if (mounted) act(() => mounted.unmount());
  root = null;
});

async function mountField(element: ReactElement): Promise<number> {
  root = await mount(element);

  return engine.handleFor("textinput");
}

function change(handle: number, value: string, caret = value.length): void {
  act(() => {
    input.send(handle, {type: "change", value, selectionStart: caret, selectionEnd: caret});
  });
}

function valuesSentTo(handle: number): unknown[] {
  return engine
    .propsSentTo(handle)
    .filter((p) => "value" in p)
    .map((p) => p.value);
}

describe("textinput change events", () => {
  test("onChange gets the new value and selection in UTF-16 units", async () => {
    const seen: Change[] = [];
    const field = await mountField(
      <textinput
        onChange={(e: CrTextChangeEvent) =>
          seen.push({
            value: e.value,
            selectionStart: e.selectionStart,
            selectionEnd: e.selectionEnd,
          })
        }
      />,
    );

    act(() => {
      input.send(field, {type: "change", value: "a\u{1F600}", selectionStart: 3, selectionEnd: 3});
    });

    expect(seen).toEqual([{value: "a\u{1F600}", selectionStart: 3, selectionEnd: 3}]);
  });

  test("a controlled field that accepts the edit is not sent its value twice", async () => {
    function Field() {
      const [value, setValue] = useState("");

      return <textinput value={value} onChange={(e: CrTextChangeEvent) => setValue(e.value)} />;
    }

    const field = await mountField(<Field />);
    change(field, "h");
    change(field, "hi");

    expect(valuesSentTo(field)).toEqual(["h", "hi"]);
  });

  test("a controlled field that ignores the edit gets its own value sent back", async () => {
    const field = await mountField(<textinput value="fixed" onChange={() => {}} />);
    change(field, "fixedx");

    expect(valuesSentTo(field)).toEqual(["fixed"]);
  });

  test("a controlled field that rewrites the edit ends on the rewritten value", async () => {
    function Upper() {
      const [value, setValue] = useState("");

      return <textinput value={value} onChange={(e: CrTextChangeEvent) => setValue(e.value.toUpperCase())} />;
    }

    const field = await mountField(<Upper />);
    change(field, "ab");

    expect(valuesSentTo(field).at(-1)).toBe("AB");
  });

  describe("a field that clears itself on Return", () => {
    let submitted = "";

    function Add() {
      const [draft, setDraft] = useState("");

      return (
        <textinput
          value={draft}
          onChange={(e: CrTextChangeEvent) => setDraft(e.value)}
          onKeyDown={(e: CrKeyboardEvent) => {
            if (e.key !== "Return") return;

            submitted = draft;
            setDraft("");
          }}
        />
      );
    }

    async function submitDraft(): Promise<number> {
      const field = await mountField(<Add />);
      change(field, "buy milk");
      act(() => {
        input.send(field, {type: "keyDown", key: "Return", code: "Return"});
      });

      return field;
    }

    test("Return's handler sees the typed draft", async () => {
      await submitDraft();

      expect(submitted).toBe("buy milk");
    });

    test("the emptied value is sent to the field", async () => {
      const field = await submitDraft();

      expect(valuesSentTo(field).at(-1)).toBe("");
    });

    test("typing after the clear is sent again", async () => {
      const field = await submitDraft();

      change(field, "x");

      expect(valuesSentTo(field).at(-1)).toBe("x");
    });
  });

  test("an app editing through onTextInput alone stays in step without a resend", async () => {
    function Legacy() {
      const [value, setValue] = useState("ab");

      return <textinput value={value} onTextInput={(e: {text: string}) => setValue((v) => v + e.text)} />;
    }

    const field = await mountField(<Legacy />);
    act(() => {
      input.send(field, {type: "textInput", text: "c"});
      input.send(field, {type: "change", value: "abc", selectionStart: 3, selectionEnd: 3});
    });

    expect(valuesSentTo(field)).toEqual(["abc"]);
  });

  test("an uncontrolled field is never sent a value", async () => {
    const field = await mountField(<textinput placeholder="free" />);
    change(field, "anything");

    expect(valuesSentTo(field)).toEqual([]);
  });

  test("onSelect gets caret and selection moves", async () => {
    const seen: [number, number][] = [];
    const field = await mountField(<textinput value="hello" onSelect={(e: CrTextSelectEvent) => seen.push([e.selectionStart, e.selectionEnd])} />);

    act(() => {
      input.send(field, {type: "select", selectionStart: 1, selectionEnd: 4});
    });

    expect(seen).toEqual([[1, 4]]);
    expect(valuesSentTo(field)).toEqual([]);
  });
});
