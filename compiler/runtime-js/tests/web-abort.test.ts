import {describe, expect, test} from "bun:test";

import {CrAbortController, installAbort} from "../src/globals/abort-controller.js";
import {CrAbortSignal, removeAbortAlgorithm} from "../src/globals/abort-signal.js";
import {CrDOMException} from "../src/globals/dom-exception.js";
import {ADD_ABORT_ALGORITHM} from "../src/globals/abort-algorithm.js";
import {CrEventTarget} from "../src/globals/event-target.js";
import {CrEvent} from "../src/globals/event.js";
import {abortOf} from "./support/abort-events.js";

function caught(fn: () => void): unknown {
  try {
    fn();
  } catch (error) {
    return error;
  }

  throw new Error("expected a throw");
}

describe("AbortSignal state", () => {
  test("new AbortSignal() throws TypeError", () => {
    expect(() => new CrAbortSignal()).toThrow(TypeError);
  });

  test("a new controller's signal is not aborted and has no reason", () => {
    const controller = new CrAbortController();

    expect([controller.signal.aborted, controller.signal.reason]).toEqual([false, undefined]);
    expect(() => controller.signal.throwIfAborted()).not.toThrow();
  });

  test("the controller hands out one signal, an event target", () => {
    const controller = new CrAbortController();

    expect(controller.signal).toBe(controller.signal);
    expect(controller.signal).toBeInstanceOf(CrEventTarget);
  });

  test("abort() without a reason uses an AbortError DOMException", () => {
    const controller = new CrAbortController();

    controller.abort();

    expect(controller.signal.aborted).toBe(true);
    expect(controller.signal.reason).toBeInstanceOf(CrDOMException);
    expect(controller.signal.reason).toMatchObject({name: "AbortError", code: 20});
  });

  test("throwIfAborted throws the default AbortError reason", () => {
    const controller = new CrAbortController();
    controller.abort();

    expect(caught(() => controller.signal.throwIfAborted())).toBe(controller.signal.reason);
  });

  test("abort(reason) keeps any reason and throwIfAborted throws it", () => {
    const controller = new CrAbortController();

    controller.abort("why");

    expect(controller.signal.reason).toBe("why");
    expect(caught(() => controller.signal.throwIfAborted())).toBe("why");
  });

  test("controller and signal report their DOM class names", () => {
    const controller = new CrAbortController();

    expect(Object.prototype.toString.call(controller)).toBe("[object AbortController]");
    expect(Object.prototype.toString.call(controller.signal)).toBe("[object AbortSignal]");
  });
});

describe("AbortSignal abort event", () => {
  test("abort fires onabort then listeners, once; later aborts keep the first reason", () => {
    const controller = new CrAbortController();
    const events: string[] = [];
    controller.signal.onabort = (event: CrEvent) => events.push(`on:${event.type}:${event.isTrusted}`);
    controller.signal.addEventListener("abort", (event) => events.push(`listener:${(event.target as CrAbortSignal).aborted}`));

    controller.abort(1);
    controller.abort(2);

    expect(events).toEqual(["on:abort:false", "listener:true"]);
    expect(controller.signal.reason).toBe(1);
  });

  test("abort algorithms run before the abort event", () => {
    const controller = new CrAbortController();
    const order: string[] = [];
    controller.signal.addEventListener("abort", () => order.push("event"));
    controller.signal[ADD_ABORT_ALGORITHM](() => order.push("algorithm"));

    controller.abort();

    expect(order).toEqual(["algorithm", "event"]);
  });

  test("removeAbortAlgorithm drops an algorithm", () => {
    const controller = new CrAbortController();
    const ran: string[] = [];
    const algorithm = (): void => {
      ran.push("algorithm");
    };
    controller.signal[ADD_ABORT_ALGORITHM](algorithm);

    removeAbortAlgorithm(controller.signal, algorithm);
    controller.abort();

    expect(ran).toEqual([]);
  });

  test("event listeners with signal are removed before other abort listeners run", () => {
    const controller = new CrAbortController();
    const target = new CrEventTarget();
    let fired = 0;
    controller.signal.addEventListener("abort", () => target.dispatchEvent(new CrEvent("x")));
    target.addEventListener("x", () => fired++, {signal: controller.signal});

    controller.abort();

    expect(fired).toBe(0);
  });

  test("a throwing abort listener doesn't stop the others", () => {
    const scope = globalThis as {reportError?: unknown};
    const saved = scope.reportError;
    const reported: unknown[] = [];
    scope.reportError = (error: unknown) => reported.push(error);
    try {
      const controller = new CrAbortController();
      let second = false;
      controller.signal.addEventListener("abort", () => {
        throw new Error("x");
      });
      controller.signal.addEventListener("abort", () => {
        second = true;
      });

      controller.abort();

      expect(second).toBe(true);
      expect(reported).toEqual([new Error("x")]);
    } finally {
      scope.reportError = saved;
    }
  });
});

describe("AbortSignal.abort and AbortSignal.timeout", () => {
  test("AbortSignal.abort() is aborted with an AbortError", () => {
    const signal = CrAbortSignal.abort();

    expect(signal.aborted).toBe(true);
    expect(signal.reason).toMatchObject({name: "AbortError"});
  });

  test("AbortSignal.abort(reason) keeps the reason", () => {
    expect(CrAbortSignal.abort(42).reason).toBe(42);
  });

  test("AbortSignal.timeout is not aborted at first", () => {
    expect(CrAbortSignal.timeout(5).aborted).toBe(false);
  });

  test("AbortSignal.timeout aborts with a TimeoutError", async () => {
    const signal = CrAbortSignal.timeout(5);

    await abortOf(signal);

    expect(signal.aborted).toBe(true);
    expect(signal.reason).toBeInstanceOf(CrDOMException);
    expect(signal.reason).toMatchObject({name: "TimeoutError", code: 23});
  });

  test.each([-1, Number.NaN])("AbortSignal.timeout(%p) throws TypeError", (delay) => {
    expect(() => CrAbortSignal.timeout(delay)).toThrow(TypeError);
  });
});

describe("installAbort", () => {
  test("installs AbortController and AbortSignal when missing", () => {
    const scope: Record<string, unknown> = {};

    installAbort(scope);

    expect([scope.AbortController, scope.AbortSignal]).toEqual([CrAbortController, CrAbortSignal]);
  });

  test("keeps existing classes", () => {
    const scope: Record<string, unknown> = {AbortController, AbortSignal};

    installAbort(scope);

    expect(scope.AbortController).toBe(AbortController);
    expect(scope.AbortSignal).toBe(AbortSignal);
  });
});
