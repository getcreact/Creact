import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import {useBridgeQuery} from "../src/bridge/hooks.js";
import {MockBridge} from "../src/bridge/mock-bridge.js";
import type {CrQueryState} from "../src/bridge/types.js";
import {installNullEngine, render} from "./support/render.js";

interface Queries {
  "count/get": {req: null; res: number};
}

let uninstall: () => void;

beforeEach(() => {
  uninstall = installNullEngine();
});

afterEach(() => {
  uninstall();
});

function deferredAnswers() {
  const pending: ((value: number) => void)[] = [];
  const bridge = new MockBridge<{type: string}, {type: string}, Queries>({
    queries: {
      "count/get": () => new Promise<number>((resolve) => pending.push(resolve)),
    },
  });

  function answer(request: number, value: number): void {
    const resolve = pending[request];
    if (!resolve) throw new Error(`request ${request} was never sent`);

    resolve(value);
  }

  return {bridge, pending, answer};
}

async function renderQuery(bridge: MockBridge<{type: string}, {type: string}, Queries>) {
  const states: CrQueryState<number>[] = [];

  function Probe() {
    states.push(useBridgeQuery<Queries, "count/get">(bridge, "count/get", null));

    return null;
  }

  const unmount = await render(<Probe />, bridge);

  function latest(): CrQueryState<number> {
    const state = states.at(-1);
    if (!state) throw new Error("the probe never rendered");

    return state;
  }

  return {latest, unmount};
}

describe("useBridgeQuery", () => {
  test("refetch before the first answer sends a second request", async () => {
    const {bridge, pending} = deferredAnswers();
    const q = await renderQuery(bridge);
    expect(pending).toHaveLength(1);

    await act(async () => {
      q.latest().refetch();
    });

    expect(pending).toHaveLength(2);
    q.unmount();
  });

  test("an older answer does not overwrite a newer one", async () => {
    const {bridge, answer} = deferredAnswers();
    const q = await renderQuery(bridge);

    await act(async () => {
      answer(0, 1);
    });
    await act(async () => {
      q.latest().refetch();
    });
    await act(async () => {
      q.latest().refetch();
    });

    await act(async () => {
      answer(2, 3);
    });
    await act(async () => {
      answer(1, 2);
    });

    expect(q.latest()).toMatchObject({status: "ok", data: 3});
    q.unmount();
  });

  test("refetch keeps its identity across answers", async () => {
    const {bridge, answer} = deferredAnswers();
    const q = await renderQuery(bridge);
    const first = q.latest().refetch;

    await act(async () => {
      answer(0, 1);
    });

    expect(q.latest().refetch).toBe(first);
    q.unmount();
  });
});
