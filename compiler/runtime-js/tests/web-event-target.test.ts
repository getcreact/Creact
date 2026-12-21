import {describe, expect, test} from "bun:test";

import {CrEventTarget} from "../src/globals/event-target.js";
import {CrEvent} from "../src/globals/event.js";

function countingListener(): {listener: () => void; calls: () => number} {
  let count = 0;

  return {
    listener: () => {
      count++;
    },
    calls: () => count,
  };
}

describe("EventTarget listener registration", () => {
  test("a listener sees target, currentTarget, phase and path, with this = the target", () => {
    const target = new CrEventTarget();
    const event = new CrEvent("ping");
    let seen: unknown[] = [];
    target.addEventListener("ping", function (this: unknown, received) {
      seen = [this, received, received.target, received.currentTarget, received.eventPhase, received.srcElement, received.composedPath()];
    });

    expect(target.dispatchEvent(event)).toBe(true);
    expect(seen).toEqual([target, event, target, target, CrEvent.AT_TARGET, target, [target]]);
  });

  test("after dispatch the event keeps its target and resets phase, currentTarget and path", () => {
    const target = new CrEventTarget();
    const event = new CrEvent("ping");

    target.dispatchEvent(event);

    expect([event.eventPhase, event.currentTarget, event.target, event.composedPath()]).toEqual([CrEvent.NONE, null, target, []]);
  });

  test("listeners for other types don't fire", () => {
    const target = new CrEventTarget();
    const counter = countingListener();
    target.addEventListener("a", counter.listener);

    target.dispatchEvent(new CrEvent("b"));

    expect(counter.calls()).toBe(0);
  });

  test("capture listeners run before non-capture ones, each in registration order", () => {
    const target = new CrEventTarget();
    const order: string[] = [];
    target.addEventListener("x", () => order.push("bubble1"));
    target.addEventListener("x", () => order.push("capture1"), true);
    target.addEventListener("x", () => order.push("bubble2"), {capture: false});
    target.addEventListener("x", () => order.push("capture2"), {capture: true});

    target.dispatchEvent(new CrEvent("x"));

    expect(order).toEqual(["capture1", "capture2", "bubble1", "bubble2"]);
  });

  test("a listener added again with the same type, callback and capture is ignored", () => {
    const target = new CrEventTarget();
    const counter = countingListener();
    target.addEventListener("x", counter.listener);
    target.addEventListener("x", counter.listener);
    target.addEventListener("x", counter.listener, {once: true});
    target.addEventListener("x", counter.listener, true);

    target.dispatchEvent(new CrEvent("x"));

    expect(counter.calls()).toBe(2);
  });

  test("removeEventListener without capture keeps a capture listener", () => {
    const target = new CrEventTarget();
    const counter = countingListener();
    target.addEventListener("x", counter.listener, true);

    target.removeEventListener("x", counter.listener);
    target.dispatchEvent(new CrEvent("x"));

    expect(counter.calls()).toBe(1);
  });

  test("removeEventListener with capture removes a capture listener", () => {
    const target = new CrEventTarget();
    const counter = countingListener();
    target.addEventListener("x", counter.listener, true);

    target.removeEventListener("x", counter.listener, {capture: true});
    target.dispatchEvent(new CrEvent("x"));

    expect(counter.calls()).toBe(0);
  });

  test("null and undefined callbacks are ignored", () => {
    const target = new CrEventTarget();

    target.addEventListener("x", null);
    target.removeEventListener("x", undefined);

    expect(target.dispatchEvent(new CrEvent("x"))).toBe(true);
  });

  test("once removes the listener before it runs", () => {
    const target = new CrEventTarget();
    let calls = 0;
    target.addEventListener(
      "x",
      () => {
        calls++;
        target.dispatchEvent(new CrEvent("x"));
      },
      {once: true},
    );

    target.dispatchEvent(new CrEvent("x"));
    target.dispatchEvent(new CrEvent("x"));

    expect(calls).toBe(1);
  });

  test("a listener removed during dispatch does not run", () => {
    const target = new CrEventTarget();
    const order: string[] = [];
    const second = (): void => {
      order.push("second");
    };
    target.addEventListener("x", () => {
      order.push("first");
      target.removeEventListener("x", second);
    });
    target.addEventListener("x", second);

    target.dispatchEvent(new CrEvent("x"));

    expect(order).toEqual(["first"]);
  });

  test("a listener added during dispatch runs from the next dispatch on", () => {
    const target = new CrEventTarget();
    const order: string[] = [];
    target.addEventListener("x", () => {
      order.push("first");
      target.addEventListener("x", () => order.push("late"));
    });

    target.dispatchEvent(new CrEvent("x"));
    expect(order).toEqual(["first"]);
    target.dispatchEvent(new CrEvent("x"));
    expect(order).toEqual(["first", "first", "late"]);
  });

  test("a handleEvent object is called with this = the object", () => {
    const target = new CrEventTarget();
    const calls: unknown[] = [];
    const handler = {
      handleEvent(this: unknown, event: CrEvent) {
        calls.push(this, event.type);
      },
    };
    target.addEventListener("x", handler);

    target.dispatchEvent(new CrEvent("x"));

    expect(calls).toEqual([handler, "x"]);
  });

  test("handleEvent is looked up at dispatch time", () => {
    const target = new CrEventTarget();
    const calls: string[] = [];
    const handler = {handleEvent: () => calls.push("original")};
    target.addEventListener("x", handler);

    handler.handleEvent = () => calls.push("swapped");
    target.dispatchEvent(new CrEvent("x"));

    expect(calls).toEqual(["swapped"]);
  });

  test("the signal option removes the listener on abort", () => {
    const target = new CrEventTarget();
    const controller = new AbortController();
    const counter = countingListener();
    target.addEventListener("x", counter.listener, {signal: controller.signal});
    target.dispatchEvent(new CrEvent("x"));

    controller.abort();
    target.dispatchEvent(new CrEvent("x"));

    expect(counter.calls()).toBe(1);
  });

  test("an already aborted signal adds nothing", () => {
    const target = new CrEventTarget();
    const counter = countingListener();

    target.addEventListener("x", counter.listener, {signal: AbortSignal.abort()});
    target.dispatchEvent(new CrEvent("x"));

    expect(counter.calls()).toBe(0);
  });

  test("subclasses get listener semantics", () => {
    class Alarm extends CrEventTarget {
      fire(): boolean {
        return this.dispatchEvent(new CrEvent("fire", {cancelable: true}));
      }
    }
    const alarm = new Alarm();
    let target: unknown = null;
    alarm.addEventListener("fire", (event) => {
      target = event.target;
    });

    expect(alarm.fire()).toBe(true);
    expect(target).toBe(alarm);
  });
});
