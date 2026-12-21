import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {installEventDispatch} from "../src/reconciler/event-dispatch.js";
import {installInputRouter, setEventDispatch, uninstallInputRouter} from "../src/reconciler/input-router.js";
import type {CrWireEvent} from "../src/reconciler/event-types.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";

type CrRoute = (handle: number, eventJSON: string) => number;

interface CrRoutedCall {
  handle: number;
  wire: CrWireEvent;
  hostPath: readonly number[] | null;
}

let route: CrRoute | null = null;

beforeEach(() => {
  route = null;
  hostGlobals.__cr_input = {
    subscribe(listener: CrRoute): number {
      route = listener;

      return 1;
    },
    unsubscribe(): void {
      route = null;
    },
  };
});

function routeEvent(handle: number, eventJSON: string): number {
  if (!route) throw new Error("the input router is not subscribed");

  return route(handle, eventJSON);
}

afterEach(() => {
  uninstallInputRouter();
  installEventDispatch();
  clearHostGlobals("__cr_input");
});

describe("input router", () => {
  test("without event dispatch an event is accepted and nothing is prevented", () => {
    setEventDispatch(null);
    installInputRouter();

    expect(routeEvent(5, JSON.stringify({type: "click", path: [5, 1]}))).toBe(0);
  });

  test("an event that is not JSON is accepted and nothing is prevented", () => {
    setEventDispatch(null);
    installInputRouter();

    expect(routeEvent(5, "not json")).toBe(0);
  });

  test("with event dispatch the parsed event and its host path are routed", () => {
    const calls: CrRoutedCall[] = [];
    setEventDispatch({
      route(handle, wire, hostPath) {
        calls.push({handle, wire, hostPath});

        return 3;
      },
      reset() {},
    });
    installInputRouter();

    expect(routeEvent(5, JSON.stringify({type: "click", path: [5, 1]}))).toBe(3);
    expect(routeEvent(6, JSON.stringify({type: "scroll"}))).toBe(3);
    expect(calls.map((call) => [call.handle, call.wire.type, call.hostPath])).toEqual([
      [5, "click", [5, 1]],
      [6, "scroll", null],
    ]);
  });

  test("window events never reach element dispatch", () => {
    let routed = 0;
    setEventDispatch({route: () => ++routed, reset() {}});
    installInputRouter();

    expect(routeEvent(0, JSON.stringify({type: "resize", window: true}))).toBe(0);
    expect(routed).toBe(0);
  });

  test("uninstalling resets the dispatcher's pointer state", () => {
    let resets = 0;
    setEventDispatch({
      route: () => 0,
      reset() {
        resets++;
      },
    });
    installInputRouter();
    uninstallInputRouter();

    expect(resets).toBe(1);
    expect(route).toBeNull();
  });
});
