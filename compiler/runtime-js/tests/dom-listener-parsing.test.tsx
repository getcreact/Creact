/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, spyOn, test} from "bun:test";

import {forgetHeardEvents, startQuietEvents, stopQuietEvents} from "../src/reconciler/event-interest.js";

import {$, input, installDomElementHarness, mount, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

const POINTER_MOVE = {type: "pointerMove", x: 1, y: 1};

function parsesForPointerMove(): number {
  const parses = spyOn(JSON, "parse");
  try {
    input.send(handleById("c"), POINTER_MOVE);

    return parses.mock.calls.length;
  } finally {
    parses.mockRestore();
  }
}

describe("listener-driven event parsing", () => {
  beforeEach(async () => {
    await mount(rowsPage());
  });

  test("an engine event no listener's type covers is not parsed", () => {
    const withoutListeners = parsesForPointerMove();
    $("c").addEventListener("keydown", () => {});

    expect(parsesForPointerMove()).toBe(withoutListeners);
  });

  test("a removed listener stops its type from being parsed", () => {
    const listener = () => {};
    $("c").addEventListener("keydown", listener);
    const beforeAdding = parsesForPointerMove();
    $("page").addEventListener("pointermove", listener);
    $("page").removeEventListener("pointermove", listener);

    expect(parsesForPointerMove()).toBe(beforeAdding);
  });
});

describe("a listener with an already aborted signal", () => {
  let quiet: string[] = [];

  beforeEach(async () => {
    await mount(rowsPage());
    quiet = [];
    forgetHeardEvents();
    startQuietEvents({
      subscribe: () => 1,
      unsubscribe: () => {},
      setQuietEvents(types: string) {
        quiet = types.split(" ");
      },
    });
  });

  afterEach(() => {
    stopQuietEvents();
  });

  test("leaves its event type quiet", () => {
    $("c").addEventListener("wheel", () => {}, {signal: AbortSignal.abort()});

    expect(quiet).toContain("wheel");
  });

  test("never subscribes to input", () => {
    const before = input.count;
    $("c").addEventListener("wheel", () => {}, {signal: AbortSignal.abort()});

    expect(input.count).toBe(before);
  });
});
