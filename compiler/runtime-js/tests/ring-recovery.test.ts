import {afterEach, beforeEach, describe, expect, spyOn, test} from "bun:test";

import {flushCommands, opSetProps} from "../src/reconciler/host-ops.js";
import {CommandRing} from "../src/reconciler/wire/command-ring.js";
import {MAX_DYNAMIC_KEYS, MAX_DYNAMIC_VALUES} from "../src/reconciler/wire/interned-table.js";
import {OP_APPEND_CHILD, OP_DEFINE_KEY, OP_SET_PROPS} from "../src/reconciler/wire/opcodes.js";
import {ReplayJournal} from "../src/reconciler/wire/replay-journal.js";
import {ModelTree} from "./support/model-tree.js";
import {installRingEngine} from "./support/ring-engine-install.js";
import {SMALL_CAPACITY} from "./support/ring.js";
import {StrictRingHost} from "./support/strict-ring-host.js";

let errors: string[];
let originalError: typeof console.error;

beforeEach(() => {
  errors = [];
  originalError = console.error;
  console.error = (...args: unknown[]) => {
    errors.push(args.join(" "));
  };
});

afterEach(() => {
  console.error = originalError;
});

function setProps(ring: CommandRing, handle: number, props: Record<string, unknown>): void {
  ring.setProps(handle, props, Object.keys(props));
}

function fillRing(ring: CommandRing, bytes: number): void {
  for (let i = 0; ring.pendingBytes < bytes; i++) setProps(ring, 5000 + i, {width: i});
}

describe("command ring failure recovery", () => {
  test("a rejected flush never leaves later frames referencing ids the host dropped", () => {
    const host = new StrictRingHost();
    const ring = new CommandRing(host);
    host.rejectOnce((cmd) => cmd.op === OP_DEFINE_KEY);

    for (let handle = 1; handle <= 3; handle++) {
      setProps(ring, handle, {novelKey: handle, cursor: "novel-cursor"});
      ring.flush();
    }

    expect(host.failures).toEqual(["injected rejection"]);
    for (let handle = 1; handle <= 3; handle++) {
      expect(host.tree.propsOf(handle)).toEqual({
        novelKey: handle,
        cursor: "novel-cursor",
      });
    }
  });

  test("commands from the rejected one onward are re-sent as JSON, earlier ones are not", () => {
    const host = new StrictRingHost();
    const ring = new CommandRing(host);
    const expected = new ModelTree();
    host.rejectOnce((cmd) => cmd.op === OP_APPEND_CHILD);

    ring.announceCreated(10, "box");
    setProps(ring, 10, {width: 1});
    ring.appendChild(1, 10);
    setProps(ring, 10, {height: 2});
    ring.insertBefore(1, 11, 10);
    ring.removeChild(1, 11);
    ring.destroy(11);
    ring.setRoot(1);
    ring.flush();

    expected.setProps(10, {width: 1});
    expected.appendChild(1, 10);
    expected.setProps(10, {height: 2});
    expected.insertBefore(1, 11, 10);
    expected.removeChild(1, 11);
    expected.destroy(11);
    expected.setRoot(1);

    expect(host.jsonOps).toEqual(["appendChild 1 10", "setProps 10", "insertBefore 1 11 10", "removeChild 1 11", "destroy 11", "setRoot 1"]);
    expect(host.tree).toEqual(expected);
  });

  test("a flush rejected in the middle of a setProps delivers that setProps once, whole", () => {
    const host = new StrictRingHost(SMALL_CAPACITY);
    const ring = new CommandRing(host);
    fillRing(ring, 40_000);
    const text = "t".repeat(10_000);
    host.rejectOnce((cmd) => cmd.op === OP_SET_PROPS && cmd.words[0] === 99);

    setProps(ring, 99, {width: 5, text});
    ring.flush();

    expect(host.failures).toEqual(["injected rejection"]);
    expect(host.jsonOps).toEqual(["setProps 99"]);
    expect(host.tree.propsOf(99)).toEqual({width: 5, text});
  });

  test("a failure is logged once per incident, not once per frame", () => {
    const host = new StrictRingHost();
    const ring = new CommandRing(host);
    for (let i = 0; i < 3; i++) {
      host.rejectOnce(() => true);
      setProps(ring, 1, {width: i});
      ring.flush();
    }
    expect(errors).toHaveLength(1);

    setProps(ring, 1, {width: 10});
    ring.flush();
    host.rejectOnce(() => true);
    setProps(ring, 1, {width: 11});
    ring.flush();

    expect(errors).toHaveLength(2);
    expect(host.tree.propsOf(1)).toEqual({width: 11});
  });

  test("a setProps that throws a non-ring error still closes its journal entry", () => {
    const host = new StrictRingHost();
    const ring = new CommandRing(host);
    const end = spyOn(ReplayJournal.prototype, "end");
    const props = {
      get width(): number {
        throw new Error("boom");
      },
    };

    try {
      expect(() => ring.setProps(1, props, ["width"])).toThrow("boom");
      expect(end).toHaveBeenCalledTimes(1);
    } finally {
      end.mockRestore();
    }
  });

  test("an op too large for the ring is delivered as JSON after everything queued before it", () => {
    const host = new StrictRingHost(SMALL_CAPACITY);
    const ring = new CommandRing(host);
    const text = "x".repeat(SMALL_CAPACITY);

    setProps(ring, 1, {width: 1});
    setProps(ring, 1, {width: 2, text});
    ring.flush();

    expect(host.failures).toEqual([]);
    expect(host.jsonOps).toEqual(["setProps 1"]);
    expect(host.tree.propsOf(1)).toEqual({width: 2, text});
  });
});

describe("dynamic id lifecycle", () => {
  test("a prop key too long for the ring never leaves its id mapped but undefined", () => {
    const host = new StrictRingHost(SMALL_CAPACITY);
    const uninstall = installRingEngine(host);
    const longKey = "k".repeat(SMALL_CAPACITY / 4);

    try {
      opSetProps(1, {[longKey]: 1});
      opSetProps(2, {[longKey]: 2, width: 3});
      flushCommands();
    } finally {
      uninstall();
    }

    expect(host.failures).toEqual([]);
    expect(host.tree.propsOf(1)).toEqual({[longKey]: 1});
    expect(host.tree.propsOf(2)).toEqual({[longKey]: 2, width: 3});
  });

  test("an endless stream of distinct short values never exhausts the tables", () => {
    const host = new StrictRingHost();
    const ring = new CommandRing(host);
    const total = MAX_DYNAMIC_VALUES * 2 + 100;
    for (let i = 0; i < total; i++) {
      setProps(ring, 1, {cursor: `c-${i}`});
      if (i % 500 === 0) ring.flush();
    }
    setProps(ring, 2, {class: ["fresh-a", "fresh-b"]});
    ring.flush();

    expect(host.failures).toEqual([]);
    expect(host.tree.propsOf(1)).toEqual({cursor: `c-${total - 1}`});
    expect(host.tree.propsOf(2)).toEqual({class: ["fresh-a", "fresh-b"]});
  });

  test("an endless stream of distinct prop keys never drops a prop", () => {
    const host = new StrictRingHost();
    const ring = new CommandRing(host);
    const total = MAX_DYNAMIC_KEYS + 100;
    for (let i = 0; i < total; i++) {
      setProps(ring, 1, {[`k${i}`]: i});
      if (i % 500 === 0) ring.flush();
    }
    ring.flush();

    expect(host.failures).toEqual([]);
    expect(Object.keys(host.tree.propsOf(1))).toHaveLength(total);
    expect(host.tree.propsOf(1)[`k${total - 1}`]).toBe(total - 1);
  });

  test("a string array larger than the whole value table is delivered whole", () => {
    const host = new StrictRingHost();
    const ring = new CommandRing(host);
    const names = Array.from({length: MAX_DYNAMIC_VALUES + 10}, (_, i) => `n${i}`);

    setProps(ring, 1, {class: names});
    ring.flush();

    expect(host.failures).toEqual([]);
    expect(host.tree.propsOf(1)).toEqual({class: names});
  });
});
