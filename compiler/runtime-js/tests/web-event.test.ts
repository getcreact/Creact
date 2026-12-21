import {describe, expect, test} from "bun:test";

import {CrCustomEvent} from "../src/globals/custom-event.js";
import {CrEventTarget} from "../src/globals/event-target.js";
import {CrEvent} from "../src/globals/event.js";

describe("Event construction", () => {
  test("requires a type", () => {
    expect(() => new (CrEvent as unknown as new () => CrEvent)()).toThrow(TypeError);
  });

  test("a new event has the spec defaults", () => {
    const event = new CrEvent("x");

    expect({
      type: event.type,
      bubbles: event.bubbles,
      cancelable: event.cancelable,
      composed: event.composed,
      defaultPrevented: event.defaultPrevented,
      isTrusted: event.isTrusted,
      eventPhase: event.eventPhase,
      target: event.target,
      currentTarget: event.currentTarget,
      srcElement: event.srcElement,
      returnValue: event.returnValue,
      cancelBubble: event.cancelBubble,
      composedPath: event.composedPath(),
    }).toEqual({
      type: "x",
      bubbles: false,
      cancelable: false,
      composed: false,
      defaultPrevented: false,
      isTrusted: false,
      eventPhase: CrEvent.NONE,
      target: null,
      currentTarget: null,
      srcElement: null,
      returnValue: true,
      cancelBubble: false,
      composedPath: [],
    });
  });

  test("takes the bubbles, cancelable and composed init flags", () => {
    const event = new CrEvent("y", {bubbles: true, cancelable: true, composed: true});

    expect([event.bubbles, event.cancelable, event.composed]).toEqual([true, true, true]);
  });

  test("type is converted to a string", () => {
    expect(new CrEvent(42 as unknown as string).type).toBe("42");
  });

  test("timeStamp comes from performance.now", () => {
    const before = performance.now();
    const event = new CrEvent("x");
    const after = performance.now();

    expect(event.timeStamp).toBeGreaterThanOrEqual(before);
    expect(event.timeStamp).toBeLessThanOrEqual(after);
  });

  test("phase constants are 0 to 3 on the class", () => {
    expect([CrEvent.NONE, CrEvent.CAPTURING_PHASE, CrEvent.AT_TARGET, CrEvent.BUBBLING_PHASE]).toEqual([0, 1, 2, 3]);
  });

  test("phase constants are 0 to 3 on instances", () => {
    const event = new CrEvent("x");

    expect([event.NONE, event.CAPTURING_PHASE, event.AT_TARGET, event.BUBBLING_PHASE]).toEqual([0, 1, 2, 3]);
  });

  test("own keys are only isTrusted, like browsers", () => {
    expect(Object.keys(new CrEvent("x"))).toEqual(["isTrusted"]);
  });

  test.each([
    ["Event", () => new CrEvent("x")],
    ["CustomEvent", () => new CrCustomEvent("x")],
    ["EventTarget", () => new CrEventTarget()],
  ])("toString tags it as %s", (name, create) => {
    expect(Object.prototype.toString.call(create())).toBe(`[object ${name}]`);
  });

  test("initEvent resets type, bubbles and cancelable", () => {
    const event = new CrEvent("a");

    event.initEvent("b", true, true);

    expect([event.type, event.bubbles, event.cancelable]).toEqual(["b", true, true]);
  });
});

describe("Event cancelation flags", () => {
  test("preventDefault does nothing on a non-cancelable event", () => {
    const event = new CrEvent("x");

    event.preventDefault();

    expect(event.defaultPrevented).toBe(false);
  });

  test("preventDefault cancels a cancelable event and clears returnValue", () => {
    const event = new CrEvent("x", {cancelable: true});

    event.preventDefault();

    expect([event.defaultPrevented, event.returnValue]).toEqual([true, false]);
  });

  test("returnValue = true does not cancel", () => {
    const event = new CrEvent("x", {cancelable: true});

    event.returnValue = true;

    expect(event.defaultPrevented).toBe(false);
  });

  test("returnValue = false cancels", () => {
    const event = new CrEvent("x", {cancelable: true});

    event.returnValue = false;

    expect(event.defaultPrevented).toBe(true);
  });

  test("cancelBubble can be set but not cleared", () => {
    const event = new CrEvent("x");

    event.cancelBubble = true;
    event.cancelBubble = false;

    expect(event.cancelBubble).toBe(true);
  });
});

describe("CustomEvent", () => {
  test("detail defaults to null", () => {
    expect(new CrCustomEvent("x").detail).toBeNull();
  });

  test("takes detail and the event init flags", () => {
    const detail = {a: 1};
    const event = new CrCustomEvent("x", {detail, cancelable: true});

    expect(event.detail).toBe(detail);
    expect(event.cancelable).toBe(true);
  });

  test("is an Event", () => {
    expect(new CrCustomEvent("x")).toBeInstanceOf(CrEvent);
  });
});

describe("Event constants", () => {
  test("phase constants on the class are read-only, like browsers", () => {
    const descriptor = Object.getOwnPropertyDescriptor(CrEvent, "AT_TARGET");
    expect(descriptor?.writable).toBe(false);
    expect(descriptor?.configurable).toBe(false);
    expect(descriptor?.enumerable).toBe(true);
  });
});
