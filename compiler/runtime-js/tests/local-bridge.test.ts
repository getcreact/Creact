import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {LocalBridge} from "../src/bridge/local-bridge.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";

type TestCommand = {type: "counter/add"; by: number} | {type: "counter/reset"};

type TestEvent = {type: "counter/changed"; value: number} | {type: "log"; level: "info" | "warn" | "error"; message: string};

interface TestQueries {
  "counter/value": {req: undefined; res: {value: number}};
}

type TestBridge = LocalBridge<TestCommand, TestEvent, TestQueries>;

interface PendingQuery {
  name: string;
  payload: string;
  resolve: (json: string) => void;
  reject: (reason: string) => void;
}

class NativeMock {
  dispatched: string[] = [];

  subscriberCallbacks: Array<(json: string) => void> = [];

  pendingQueries: PendingQuery[] = [];

  dispatch = (json: string) => {
    this.dispatched.push(json);
  };

  subscribe = (cb: (json: string) => void) => {
    this.subscriberCallbacks.push(cb);

    return this.subscriberCallbacks.length;
  };

  unsubscribe = (token: number) => {
    delete this.subscriberCallbacks[token - 1];
  };

  query = (name: string, payload: string, resolve: (s: string) => void, reject: (s: string) => void) => {
    this.pendingQueries.push({name, payload, resolve, reject});
  };

  lastDispatched(): unknown {
    const json = this.dispatched.at(-1);
    if (json === undefined) throw new Error("nothing was dispatched");

    return JSON.parse(json);
  }

  firstQuery(): PendingQuery {
    const query = this.pendingQueries[0];
    if (!query) throw new Error("no query reached the native shim");

    return query;
  }

  emitEvent(ev: TestEvent) {
    const json = JSON.stringify(ev);
    for (const cb of this.subscriberCallbacks) {
      if (cb) cb(json);
    }
  }
}

let mock: NativeMock;

function makeBridge(): TestBridge {
  return new LocalBridge<TestCommand, TestEvent, TestQueries>();
}

beforeEach(() => {
  mock = new NativeMock();
  hostGlobals.__cr_native = mock;
});

afterEach(() => {
  clearHostGlobals("__cr_native");
});

describe("LocalBridge", () => {
  test("dispatch forwards the JSON-stringified command to the native shim", () => {
    const b = makeBridge();
    const cmd: TestCommand = {type: "counter/add", by: 2};
    b.dispatch(cmd);
    expect(mock.dispatched).toHaveLength(1);
    expect(mock.lastDispatched()).toEqual(cmd);
  });

  test("subscribe receives the parsed event from the native subscriber", () => {
    const b = makeBridge();
    const received: TestEvent[] = [];
    b.subscribe((ev) => received.push(ev));
    mock.emitEvent({
      type: "log",
      level: "info",
      message: "hi",
    });
    expect(received).toHaveLength(1);
    expect(received[0]).toMatchObject({type: "log", message: "hi"});
  });

  test("unsubscribe stops further events from arriving", () => {
    const b = makeBridge();
    const received: TestEvent[] = [];
    const unsub = b.subscribe((ev) => received.push(ev));
    mock.emitEvent({type: "log", level: "info", message: "first"});
    unsub();
    mock.emitEvent({type: "log", level: "info", message: "second"});
    expect(received).toHaveLength(1);
    expect(received[0]).toMatchObject({message: "first"});
  });

  test("query sends the query name to the native shim", () => {
    void makeBridge().query("counter/value", undefined);

    expect(mock.pendingQueries.map((q) => q.name)).toEqual(["counter/value"]);
  });

  test("query resolves with parsed JSON when the native shim resolves", async () => {
    const b = makeBridge();
    const promise = b.query("counter/value", undefined);
    mock.firstQuery().resolve(JSON.stringify({value: 7}));

    expect(await promise).toEqual({value: 7});
  });

  test("query rejects with an Error when the native shim rejects", async () => {
    const b = makeBridge();
    const promise = b.query("counter/value", undefined);
    mock.firstQuery().reject("nope");
    await expect(promise).rejects.toThrow("nope");
  });

  test("an unparameterized bridge dispatches any command", () => {
    new LocalBridge().dispatch({type: "anything/at-all", payload: 1});

    expect(mock.lastDispatched()).toEqual({type: "anything/at-all", payload: 1});
  });

  test("an unparameterized bridge queries any name", () => {
    void new LocalBridge().query("anything/at-all", null);

    expect(mock.firstQuery().name).toBe("anything/at-all");
  });

  test("kind reads as 'local'", () => {
    const b = makeBridge();
    expect(b.kind).toBe("local");
  });
});
