import {describe, expect, spyOn, test} from "bun:test";

import {CrDOMException} from "../src/globals/dom-exception.js";
import {CrEventTarget} from "../src/globals/event-target.js";
import {CrEvent} from "../src/globals/event.js";
import {collectReportedErrors, withoutReportError} from "./support/reported-errors.js";
import {thrown} from "./support/thrown.js";

const reported = collectReportedErrors();

function dispatchOrder(register: (target: CrEventTarget, order: string[]) => void): string[] {
  const target = new CrEventTarget();
  const order: string[] = [];
  register(target, order);
  target.dispatchEvent(new CrEvent("x"));

  return order;
}

describe("EventTarget propagation", () => {
  test("stopImmediatePropagation stops later listeners", () => {
    const order = dispatchOrder((target, log) => {
      target.addEventListener("x", (event) => {
        log.push("a");
        event.stopImmediatePropagation();
      });
      target.addEventListener("x", () => log.push("b"));
    });

    expect(order).toEqual(["a"]);
  });

  test("stopImmediatePropagation in a capture listener also skips non-capture ones", () => {
    const order = dispatchOrder((target, log) => {
      target.addEventListener("x", () => log.push("bubble"));
      target.addEventListener(
        "x",
        (event) => {
          log.push("capture");
          event.stopImmediatePropagation();
        },
        true,
      );
    });

    expect(order).toEqual(["capture"]);
  });

  test("stopPropagation at the target still runs the other listeners on it", () => {
    const order = dispatchOrder((target, log) => {
      target.addEventListener("x", (event) => {
        log.push("a");
        event.stopPropagation();
      });
      target.addEventListener("x", () => log.push("b"));
    });

    expect(order).toEqual(["a", "b"]);
  });

  test("propagation flags are cleared after dispatch", () => {
    const target = new CrEventTarget();
    target.addEventListener("x", (event) => event.stopImmediatePropagation());
    const event = new CrEvent("x");

    target.dispatchEvent(event);

    expect(event.cancelBubble).toBe(false);
  });

  test("a stopped event can be dispatched again", () => {
    const target = new CrEventTarget();
    let calls = 0;
    target.addEventListener("x", (event) => {
      calls++;
      event.stopImmediatePropagation();
    });
    const event = new CrEvent("x");

    target.dispatchEvent(event);
    target.dispatchEvent(event);

    expect(calls).toBe(2);
  });

  test("an event stopped before dispatch reaches nobody", () => {
    const target = new CrEventTarget();
    let calls = 0;
    target.addEventListener("x", () => calls++);
    const event = new CrEvent("x");

    event.stopPropagation();
    target.dispatchEvent(event);

    expect(calls).toBe(0);
  });
});

describe("EventTarget cancelation", () => {
  test("dispatchEvent returns false when a listener cancels", () => {
    const target = new CrEventTarget();
    target.addEventListener("x", (event) => event.preventDefault());

    expect(target.dispatchEvent(new CrEvent("x", {cancelable: true}))).toBe(false);
  });

  test("dispatchEvent returns true for a non-cancelable event", () => {
    const target = new CrEventTarget();
    target.addEventListener("x", (event) => event.preventDefault());

    expect(target.dispatchEvent(new CrEvent("x"))).toBe(true);
  });

  test("a passive listener can't cancel", () => {
    const target = new CrEventTarget();
    let preventedInside = true;
    target.addEventListener(
      "x",
      (event) => {
        event.preventDefault();
        preventedInside = event.defaultPrevented;
      },
      {passive: true},
    );

    expect(target.dispatchEvent(new CrEvent("x", {cancelable: true}))).toBe(true);
    expect(preventedInside).toBe(false);
  });

  test("a non-passive listener next to a passive one still cancels", () => {
    const target = new CrEventTarget();
    target.addEventListener("x", (event) => event.preventDefault(), {passive: true});
    target.addEventListener("x", (event) => event.preventDefault());

    expect(target.dispatchEvent(new CrEvent("x", {cancelable: true}))).toBe(false);
  });
});

describe("EventTarget dispatch errors", () => {
  test("dispatching an event that is being dispatched throws InvalidStateError", () => {
    const target = new CrEventTarget();
    const other = new CrEventTarget();
    let error: Error | null = null;
    target.addEventListener("x", (event) => {
      error = thrown(() => other.dispatchEvent(event));
    });

    target.dispatchEvent(new CrEvent("x"));

    expect(error).toBeInstanceOf(CrDOMException);
    expect(error).toMatchObject({name: "InvalidStateError"});
  });

  test("dispatchEvent rejects non-events", () => {
    expect(() => new CrEventTarget().dispatchEvent({type: "x"} as never)).toThrow(TypeError);
  });

  test("a handleEvent object without handleEvent reports a TypeError", () => {
    const target = new CrEventTarget();
    target.addEventListener("x", {} as never);

    target.dispatchEvent(new CrEvent("x"));

    expect(reported).toHaveLength(1);
    expect(reported[0]).toBeInstanceOf(TypeError);
  });

  test("a throwing listener is reported and the rest still run", () => {
    const target = new CrEventTarget();
    const boom = new Error("boom");
    let ran = false;
    target.addEventListener("x", () => {
      throw boom;
    });
    target.addEventListener("x", () => {
      ran = true;
    });

    expect(target.dispatchEvent(new CrEvent("x"))).toBe(true);
    expect(ran).toBe(true);
    expect(reported).toEqual([boom]);
  });

  test("a throwing listener is logged with console.error when there is no reportError", () => {
    const logged = spyOn(console, "error").mockImplementation(() => {});
    const failure = new Error("fallback");
    try {
      withoutReportError(() => {
        const target = new CrEventTarget();
        target.addEventListener("x", () => {
          throw failure;
        });
        target.dispatchEvent(new CrEvent("x"));
      });

      expect(logged.mock.calls[0]?.[0]).toBe(failure);
    } finally {
      logged.mockRestore();
    }
  });
});
