/** @jsxImportSource ../src */
import {afterAll, afterEach, beforeAll, beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrCompositionEndEvent, CrCompositionUpdateEvent} from "../src/reconciler/event-types.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {FakeInput} from "./support/input.js";
import {JsonEngineMock} from "./support/json-engine.js";
import {createTestRoot} from "./support/render.js";
import {hostGlobals, saveHostGlobals} from "./support/globals.js";
import resetHostState from "../src/testing/host-state.js";

const engine = new JsonEngineMock();
const input = new FakeInput();

let restoreGlobals: () => void;

beforeAll(() => {
  restoreGlobals = saveHostGlobals("__cr_engine", "__cr_styles", "__cr_input");
  hostGlobals.__cr_engine = engine;
  hostGlobals.__cr_styles = {};
  hostGlobals.__cr_input = input;
  resetHostState();
});

afterAll(() => {
  resetHostState();
  restoreGlobals();
});

const EVENT_MEMBERS = [
  "type",
  "target",
  "currentTarget",
  "eventPhase",
  "bubbles",
  "cancelable",
  "defaultPrevented",
  "timeStamp",
  "nativeEvent",
  "stopPropagation",
  "preventDefault",
  "isPropagationStopped",
  "isDefaultPrevented",
  "data",
  "text",
] as const;

const UPDATE_JSON = '{"type":"compositionUpdate","text":"\u306b\u307b","start":3,"length":0}';

const END_JSON = '{"type":"compositionEnd"}';

function freshRoot(): Promise<CrRoot> {
  invalidateStyleCache();

  return createTestRoot();
}

interface CrSentComposition {
  handle: number;
  updates: CrCompositionUpdateEvent[];
  ends: CrCompositionEndEvent[];
}

async function sendCompositionToTextInput(root: CrRoot): Promise<CrSentComposition> {
  const updates: CrCompositionUpdateEvent[] = [];
  const ends: CrCompositionEndEvent[] = [];
  await act(async () => {
    root.render(<textinput onCompositionUpdate={(e) => void updates.push(e)} onCompositionEnd={(e) => void ends.push(e)} />);
  });
  const handle = engine.handleFor("textinput");
  input.sendJSON(handle, UPDATE_JSON);
  input.sendJSON(handle, END_JSON);

  return {handle, updates, ends};
}

describe("composition events", () => {
  let root: CrRoot;

  beforeEach(async () => {
    root = await freshRoot();
  });

  afterEach(() => {
    act(() => root.unmount());
  });

  test("a mounted composition handler subscribes to native input", async () => {
    await sendCompositionToTextInput(root);

    expect(input.subscribed).toBe(true);
  });

  test("an update reaches the handler once, as a synthetic event with every member", async () => {
    const {updates} = await sendCompositionToTextInput(root);

    expect(updates).toHaveLength(1);
    expect(EVENT_MEMBERS.filter((member) => !(member in (updates[0] ?? {})))).toEqual([]);
  });

  test("an update carries the type, the IME text as text and data, and the target handle", async () => {
    const {handle, updates} = await sendCompositionToTextInput(root);

    expect(updates[0]).toMatchObject({type: "compositionupdate", text: "にほ", data: "にほ"});
    expect(Number(updates[0]?.target)).toBe(handle);
  });

  test("an update carries the IME selection start and length", async () => {
    const {updates} = await sendCompositionToTextInput(root);

    expect(updates[0]).toMatchObject({start: 3, length: 0});
  });

  test("an end reaches the handler once as a cancelable synthetic event", async () => {
    const {ends} = await sendCompositionToTextInput(root);

    expect(ends).toHaveLength(1);
    expect(ends[0]?.type).toBe("compositionend");
    expect(typeof ends[0]?.stopPropagation).toBe("function");
    expect(typeof ends[0]?.preventDefault).toBe("function");
  });

  test("an unreported IME selection arrives as -1, not as a missing field", async () => {
    const updates: CrCompositionUpdateEvent[] = [];

    await act(async () => {
      root.render(<textinput onCompositionUpdate={(e) => void updates.push(e)} />);
    });

    const handle = engine.handleFor("textinput");
    input.sendJSON(handle, '{"type":"compositionUpdate","text":"n","start":-1,"length":-1}');

    expect(updates).toHaveLength(1);
    expect(updates[0]).toMatchObject({start: -1, length: -1});
  });

  test("a non-textinput node also receives composition, because the router targets focus", async () => {
    const updates: CrCompositionUpdateEvent[] = [];

    await act(async () => {
      root.render(<box onCompositionUpdate={(e) => void updates.push(e)} />);
    });

    const handle = engine.handleFor("box");
    input.sendJSON(handle, UPDATE_JSON);

    expect(updates).toHaveLength(1);
    expect(updates[0]?.text).toBe("にほ");
  });
});
