import {beforeEach, describe, expect, test} from "bun:test";

import {CommandRing} from "../src/reconciler/wire/command-ring.js";
import {OP_APPEND_CHILD, OP_CREATE, OP_DESTROY, OP_INSERT_BEFORE, OP_REMOVE_CHILD, OP_SET_PROPS, OP_SET_ROOT} from "../src/reconciler/wire/opcodes.js";
import {allCommands, commandsWithOp, RingEngineMock, SMALL_CAPACITY} from "./support/ring.js";
import {decode, firstEntryOf} from "./support/ring-decoder.js";

let engine: RingEngineMock;
let ring: CommandRing;

beforeEach(() => {
  engine = new RingEngineMock();
  ring = new CommandRing(engine);
});

describe("command ring tree opcodes", () => {
  beforeEach(() => {
    ring.announceCreated(7, "text");
    ring.appendChild(1, 7);
    ring.insertBefore(1, 8, 7);
    ring.removeChild(1, 8);
    ring.destroy(8);
    ring.setRoot(1);
    ring.flush();
  });

  test("are flushed in the order they were queued", () => {
    expect(allCommands(engine).map((c) => c.op)).toEqual([OP_CREATE, OP_APPEND_CHILD, OP_INSERT_BEFORE, OP_REMOVE_CHILD, OP_DESTROY, OP_SET_ROOT]);
  });

  test("a create carries the type id as its argument and the handle as its word", () => {
    const [create] = commandsWithOp(engine, OP_CREATE);
    expect(create?.arg).toBe(1);
    expect(create?.words).toEqual([7]);
  });

  test("an insertBefore carries parent, child and anchor handles", () => {
    expect(commandsWithOp(engine, OP_INSERT_BEFORE)[0]?.words).toEqual([1, 8, 7]);
  });
});

describe("command ring flushing", () => {
  test("a full ring flushes mid-commit instead of dropping or truncating", () => {
    const small = new RingEngineMock(SMALL_CAPACITY);
    const smallRing = new CommandRing(small);
    const total = 4000;
    for (let i = 0; i < total; i++) smallRing.setProps(i + 1, {width: i}, ["width"]);
    smallRing.flush();

    const sets = commandsWithOp(small, OP_SET_PROPS);
    expect(sets.map((c) => c.words[0])).toEqual(Array.from({length: total}, (_, i) => i + 1));
    expect(sets.map((c) => firstEntryOf(c).value)).toEqual(Array.from({length: total}, (_, i) => i));
    expect(small.flushed.length).toBeGreaterThan(1);
  });

  test("every flush starts a fresh 8-byte alignment frame", () => {
    ring.setProps(1, {width: 1}, ["width"]);
    ring.flush();
    ring.setProps(2, {cursor: "abc"}, ["cursor"]);
    ring.setProps(3, {opacity: 0.35}, ["opacity"]);
    ring.flush();

    expect(engine.flushed).toHaveLength(2);
    const [, second] = engine.flushed;
    if (!second) throw new Error("expected two flushes");
    const f64 = decode(second).find((c) => c.op === OP_SET_PROPS && c.words[0] === 3);
    expect(f64 && firstEntryOf(f64).value).toBe(0.35);
  });
});
