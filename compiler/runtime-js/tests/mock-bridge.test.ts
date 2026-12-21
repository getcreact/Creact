import {describe, expect, test} from "bun:test";
import {MockBridge} from "../src/bridge/mock-bridge.js";

type TestCommand = {type: "counter/add"; by: number} | {type: "counter/reset"};

type TestEvent = {type: "counter/changed"; value: number};

interface TestQueries {
  "counter/value": {req: undefined; res: {value: number}};
  "counter/double": {req: {of: number}; res: number};
}

function makeBridge(initial = 0) {
  let value = initial;

  return new MockBridge<TestCommand, TestEvent, TestQueries>({
    queries: {
      "counter/value": () => ({value}),
      "counter/double": (req) => req.of * 2,
    },
    onCommand: (cmd, emit) => {
      if (cmd.type === "counter/add") value += cmd.by;
      else value = 0;

      emit({type: "counter/changed", value});
    },
  });
}

describe("MockBridge", () => {
  test("kind reads as 'mock'", () => {
    expect(new MockBridge().kind).toBe("mock");
  });

  test("onCommand sees each dispatched command and can emit events", () => {
    const b = makeBridge();
    const seen: TestEvent[] = [];
    b.subscribe((ev) => seen.push(ev));
    b.dispatch({type: "counter/add", by: 3});
    b.dispatch({type: "counter/add", by: 4});
    b.dispatch({type: "counter/reset"});
    expect(seen.map((e) => e.value)).toEqual([3, 7, 0]);
  });

  test("a fixed answer resolves as given", async () => {
    const b = new MockBridge<TestCommand, TestEvent, TestQueries>({queries: {"counter/value": {value: 42}}});

    expect(await b.query("counter/value", undefined)).toEqual({value: 42});
  });

  test("a function answer is called with the request", async () => {
    expect(await makeBridge().query("counter/double", {of: 21})).toBe(42);
  });

  test("a function answer is re-read on every query", async () => {
    const b = makeBridge();
    expect(await b.query("counter/value", undefined)).toEqual({value: 0});
    b.dispatch({type: "counter/add", by: 5});
    expect(await b.query("counter/value", undefined)).toEqual({value: 5});
  });

  test("a query with no configured answer rejects", async () => {
    const b = new MockBridge<TestCommand, TestEvent, TestQueries>({});
    await expect(b.query("counter/value", undefined)).rejects.toThrow('no answer configured for query "counter/value"');
  });

  test.each(["toString", "constructor", "hasOwnProperty"])("%s, inherited from Object.prototype, is not a configured answer", async (name) => {
    const b = new MockBridge<TestCommand, TestEvent, Record<string, {req: undefined; res: unknown}>>({queries: {}});

    await expect(b.query(name, undefined)).rejects.toThrow(`no answer configured for query "${name}"`);
  });

  test("emit reaches every subscriber", () => {
    const b = makeBridge();
    const first: TestEvent[] = [];
    const second: TestEvent[] = [];
    b.subscribe((ev) => first.push(ev));
    b.subscribe((ev) => second.push(ev));
    b.emit({type: "counter/changed", value: 1});

    expect([first, second]).toEqual([[{type: "counter/changed", value: 1}], [{type: "counter/changed", value: 1}]]);
  });

  test("unsubscribe stops only that subscriber", () => {
    const b = makeBridge();
    const stopped: TestEvent[] = [];
    const kept: TestEvent[] = [];
    const unsubscribe = b.subscribe((ev) => stopped.push(ev));
    b.subscribe((ev) => kept.push(ev));
    unsubscribe();
    b.emit({type: "counter/changed", value: 2});

    expect(stopped).toEqual([]);
    expect(kept).toHaveLength(1);
  });

  test("a throwing handler does not stop the other subscribers", () => {
    const b = makeBridge();
    const seen: TestEvent[] = [];
    b.subscribe(() => {
      throw new Error("boom");
    });
    b.subscribe((ev) => seen.push(ev));
    b.emit({type: "counter/changed", value: 9});
    expect(seen).toEqual([{type: "counter/changed", value: 9}]);
  });

  test("dispose drops the subscribers", () => {
    const b = makeBridge();
    const seen: TestEvent[] = [];
    b.subscribe((ev) => seen.push(ev));
    b.dispose();
    b.emit({type: "counter/changed", value: 1});
    expect(seen).toEqual([]);
  });

  test("an unparameterized mock passes any command to onCommand", () => {
    const seen: unknown[] = [];
    new MockBridge({onCommand: (cmd) => seen.push(cmd)}).dispatch({type: "whatever", n: 1});

    expect(seen).toEqual([{type: "whatever", n: 1}]);
  });

  test("an unparameterized mock answers any query name", async () => {
    expect(await new MockBridge({queries: {"any/thing": {ok: true}}}).query("any/thing", undefined)).toEqual({ok: true});
  });
});
