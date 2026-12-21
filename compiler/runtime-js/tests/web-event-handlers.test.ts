import {describe, expect, test} from "bun:test";

import {CrCustomEvent} from "../src/globals/custom-event.js";
import defineEventHandler from "../src/globals/event-handler.js";
import {CrEventTarget, installEventTarget} from "../src/globals/event-target.js";
import {CrEvent} from "../src/globals/event.js";
import installReportError from "../src/globals/report-error.js";
import installWindowAliases from "../src/globals/window-aliases.js";

class Emitter extends CrEventTarget {
  declare onping: unknown;
}
defineEventHandler(Emitter.prototype, "ping");

function installLoggingReportError(window?: CrEventTarget): {report: (error: unknown) => void; logged: unknown[]} {
  const logged: unknown[] = [];
  const scope: Record<string, unknown> = {window, console: {error: (error: unknown) => logged.push(error)}};
  installReportError(scope);

  return {report: scope.reportError as (error: unknown) => void, logged};
}

describe("defineEventHandler", () => {
  test("defaults to null", () => {
    expect(new Emitter().onping).toBeNull();
  });

  test("reads back the assigned handler", () => {
    const emitter = new Emitter();
    const handler = (): void => {};

    emitter.onping = handler;

    expect(emitter.onping).toBe(handler);
  });

  test("calls the assigned handler with this = the target", () => {
    const emitter = new Emitter();
    const calls: unknown[] = [];
    emitter.onping = function (this: unknown, event: CrEvent) {
      calls.push(this, event.type);
    };

    emitter.dispatchEvent(new CrEvent("ping"));

    expect(calls).toEqual([emitter, "ping"]);
  });

  test("keeps the position of the first assignment when replaced", () => {
    const emitter = new Emitter();
    const order: string[] = [];
    emitter.onping = () => order.push("handler1");
    emitter.addEventListener("ping", () => order.push("listener"));
    emitter.onping = () => order.push("handler2");

    emitter.dispatchEvent(new CrEvent("ping"));

    expect(order).toEqual(["handler2", "listener"]);
  });

  test.each([null, "nope"])("assigning %p removes the handler", (value) => {
    const emitter = new Emitter();
    let calls = 0;
    emitter.onping = () => calls++;

    emitter.onping = value;
    emitter.dispatchEvent(new CrEvent("ping"));

    expect(calls).toBe(0);
    expect(emitter.onping).toBeNull();
  });

  test("returning false cancels the event", () => {
    const emitter = new Emitter();
    emitter.onping = () => false;

    expect(emitter.dispatchEvent(new CrEvent("ping", {cancelable: true}))).toBe(false);
  });

  test("instances don't share handlers", () => {
    const first = new Emitter();
    first.onping = () => {};

    expect(new Emitter().onping).toBeNull();
  });
});

describe("installEventTarget", () => {
  test("installs Event, CustomEvent and EventTarget when missing", () => {
    const scope: Record<string, unknown> = {};

    installEventTarget(scope);

    expect([scope.Event, scope.CustomEvent, scope.EventTarget]).toEqual([CrEvent, CrCustomEvent, CrEventTarget]);
  });

  test("keeps an existing global and fills the others", () => {
    const keep = function Keep() {};
    const scope: Record<string, unknown> = {Event: keep};

    installEventTarget(scope);

    expect([scope.Event, scope.EventTarget]).toEqual([keep, CrEventTarget]);
  });
});

describe("installWindowAliases", () => {
  test("points self, top, parent and frames at the global", () => {
    const scope: Record<string, unknown> = {};

    installWindowAliases(scope);

    expect([scope.self, scope.top, scope.parent, scope.frames]).toEqual([scope, scope, scope, scope]);
  });

  test("keeps an existing alias", () => {
    const scope = {self: 1};

    installWindowAliases(scope);

    expect(scope.self).toBe(1);
  });
});

describe("installReportError", () => {
  test("reportError dispatches a cancelable error event on window and logs the error", () => {
    const window = new CrEventTarget();
    const {report, logged} = installLoggingReportError(window);
    const seen: unknown[] = [];
    window.addEventListener("error", (event) => {
      const errorEvent = event as CrEvent & {error: unknown; message: string};
      seen.push(errorEvent.type, errorEvent.error, errorEvent.message, errorEvent.cancelable);
    });
    const error = new Error("oops");

    report(error);

    expect(seen).toEqual(["error", error, "oops", true]);
    expect(logged).toEqual([error]);
  });

  test("a canceled error event is not logged", () => {
    const window = new CrEventTarget();
    const {report, logged} = installLoggingReportError(window);
    window.addEventListener("error", (event) => event.preventDefault());

    report("plain");

    expect(logged).toEqual([]);
  });

  test("without a window reportError just logs", () => {
    const {report, logged} = installLoggingReportError();

    report(5);

    expect(logged).toEqual([5]);
  });

  test("keeps an existing reportError", () => {
    const existing = (): void => {};
    const scope: Record<string, unknown> = {reportError: existing};

    installReportError(scope);

    expect(scope.reportError).toBe(existing);
  });

  test("reportError called from an error listener doesn't recurse", () => {
    const window = new CrEventTarget();
    const {report, logged} = installLoggingReportError(window);
    window.addEventListener("error", () => report("inner"));

    report("outer");

    expect(logged).toEqual(["inner", "outer"]);
  });
});
