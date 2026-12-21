import {beforeEach, describe, expect, spyOn, test} from "bun:test";

import {clearDevWarnings, devWarnings} from "../src/reconciler/style/dev-warnings.js";
import {CommandRing} from "../src/reconciler/wire/command-ring.js";
import {STATIC_KEY_IDS, STATIC_VALUE_IDS} from "../src/reconciler/wire/interned-table.js";
import {OP_SET_PROPS, TAG_BOOL, TAG_F32, TAG_F64, TAG_I32, TAG_NULL, TAG_NUM_ARR, TAG_STR_ID, TAG_UTF8} from "../src/reconciler/wire/opcodes.js";
import {firstCommandWithOp, RingEngineMock} from "./support/ring.js";
import {type Entry, entriesOf} from "./support/ring-decoder.js";

let engine: RingEngineMock;
let ring: CommandRing;

beforeEach(() => {
  engine = new RingEngineMock();
  ring = new CommandRing(engine);
});

function sentEntries(props: Record<string, unknown>): Entry[] {
  ring.setProps(1, props, Object.keys(props));
  ring.flush();

  return entriesOf(firstCommandWithOp(engine, OP_SET_PROPS));
}

function encodedEntry(key: string, value: unknown): Entry {
  const [entry] = sentEntries({[key]: value});
  if (!entry) throw new Error(`${key} was not encoded`);

  return entry;
}

describe("command ring value encoding", () => {
  test("a setProps carries the target handle as its word", () => {
    sentEntries({width: 1});

    expect(firstCommandWithOp(engine, OP_SET_PROPS).words).toEqual([1]);
  });

  test("an entry is keyed by the static id of its prop name", () => {
    expect(encodedEntry("width", 120).keyId).toBe(STATIC_KEY_IDS.get("width") ?? -1);
  });

  test.each([
    ["an integer", "width", 120, TAG_I32, 120],
    ["a fraction a float loses", "opacity", 0.35, TAG_F64, 0.35],
    ["a fraction a float keeps", "borderRadius", 2.5, TAG_F32, 2.5],
    ["a boolean", "focused", true, TAG_BOOL, true],
    ["null", "height", null, TAG_NULL, null],
    ["a novel string", "cursor", "some-novel-string", TAG_UTF8, "some-novel-string"],
    ["a number array", "uv", [0, 0, 0.5, 0.25], TAG_NUM_ARR, [0, 0, 0.5, 0.25]],
  ])("%s is encoded with its matching tag", (_, key, value, tag, decoded) => {
    const entry = encodedEntry(key, value);

    expect(entry.tag).toBe(tag);
    expect(entry.value).toEqual(decoded);
  });

  test("a known keyword is sent as its interned string id", () => {
    const entry = encodedEntry("flexDirection", "row");

    expect(entry.tag).toBe(TAG_STR_ID);
    expect(entry.value).toBe(STATIC_VALUE_IDS.get("row") ?? -1);
  });

  test.each([0.5, 1.25, -3.75, 2.5])("%p survives the f32 round trip and is sent as f32", (value) => {
    expect(encodedEntry("opacity", value)).toMatchObject({tag: TAG_F32, value});
  });

  test.each([0.35, 0.1, 1 / 3])("%p would lose precision as f32 and is sent as f64", (value) => {
    expect(encodedEntry("opacity", value)).toMatchObject({tag: TAG_F64, value});
  });

  test("undefined, functions and symbols are skipped like JSON.stringify does", () => {
    const entries = sentEntries({width: 10, height: undefined, onThing: () => {}, cursor: Symbol("x")});

    expect(entries.map((e) => e.keyId)).toEqual([STATIC_KEY_IDS.get("width") ?? -1]);
  });

  test("non-finite numbers become null, matching JSON.stringify", () => {
    expect(sentEntries({width: Number.NaN, height: Number.POSITIVE_INFINITY}).map((e) => e.tag)).toEqual([TAG_NULL, TAG_NULL]);
  });

  test("a long string uses the u32 length form and still decodes", () => {
    const long = "z".repeat(700);

    expect(encodedEntry("cursor", long)).toMatchObject({imm: 0, value: long});
  });

  test("non-ASCII text and surrogate pairs round-trip", () => {
    const text = "héllo 中文 🚀 tail";

    expect(encodedEntry("cursor", text).value).toBe(text);
  });
});

describe("command ring values the host cannot receive", () => {
  function warningsAfterSending(props: Record<string, unknown>): string[] {
    clearDevWarnings();
    const warned = spyOn(console, "warn").mockImplementation(() => {});
    sentEntries(props);
    warned.mockRestore();

    return devWarnings().map((warning) => warning.message);
  }

  test("a plain object value is dropped with a dev warning naming the prop", () => {
    expect(warningsAfterSending({shadow: {x: 1}})).toEqual(["prop shadow has an object value, which the host cannot receive, so it is dropped"]);
  });
});
