import {describe, expect, test} from "bun:test";

import {installEventListenerShim} from "../src/globals/event-listeners.js";
import {type CrShimEvent, FakeKeyHost, shimmedKeyHost} from "./support/window-shim-host.js";

describe("installing the window event listener shim", () => {
  test.each(["addEventListener", "removeEventListener", "dispatchEvent"])("installs window.%s", (method) => {
    expect(typeof (shimmedKeyHost().g.window as Record<string, unknown>)[method]).toBe("function");
  });

  test.each(["addEventListener", "removeEventListener"])("aliases %s onto document", (method) => {
    expect(typeof (shimmedKeyHost().g.document as Record<string, unknown>)[method]).toBe("function");
  });

  test("re-running install does not clobber an existing addEventListener", () => {
    const host = new FakeKeyHost();
    installEventListenerShim(host.g);
    const first = host.window.addEventListener;
    installEventListenerShim(host.g);

    expect(host.window.addEventListener).toBe(first);
  });
});

describe("window.dispatchEvent", () => {
  test("calls listeners for the matching type with the event", () => {
    const {window} = shimmedKeyHost();
    const types: string[] = [];
    window.addEventListener("custom", (e) => types.push(e.type));
    window.addEventListener("other", (e) => types.push(e.type));

    expect(window.dispatchEvent({type: "custom"})).toBe(true);
    expect(types).toEqual(["custom"]);
  });

  test("skips a listener removed by an earlier listener in the same dispatch", () => {
    const {window} = shimmedKeyHost();
    const calls: string[] = [];
    const second = (): void => void calls.push("second");
    window.addEventListener("custom", () => {
      calls.push("first");
      window.removeEventListener("custom", second);
    });
    window.addEventListener("custom", second);
    window.dispatchEvent({type: "custom"});

    expect(calls).toEqual(["first"]);
  });
});

describe("window listener options", () => {
  test("removeEventListener stops delivery", () => {
    const host = shimmedKeyHost();
    let count = 0;
    const listener = (): void => {
      count++;
    };
    host.window.addEventListener("keydown", listener);
    host.fire("keyDown", {key: "A"});
    host.window.removeEventListener("keydown", listener);
    host.fire("keyDown", {key: "A"});

    expect(count).toBe(1);
  });

  test("a once listener runs a single time", () => {
    const host = shimmedKeyHost();
    let count = 0;
    host.window.addEventListener("keydown", () => count++, {once: true});
    host.fire("keyDown", {key: "A"});
    host.fire("keyDown", {key: "A"});

    expect(count).toBe(1);
  });

  test("an aborted signal detaches its listener", () => {
    const host = shimmedKeyHost();
    const controller = new AbortController();
    let count = 0;
    host.window.addEventListener("keydown", () => count++, {signal: controller.signal});
    host.fire("keyDown", {key: "A"});
    controller.abort();
    host.fire("keyDown", {key: "A"});

    expect(count).toBe(1);
  });

  describe("one function listening in capture and bubble", () => {
    function sharedListenerLog(removeCapture: boolean): string[] {
      const host = shimmedKeyHost();
      const log: string[] = [];
      const bubble = (): void => void log.push("bubble");
      const shared = (): void => void log.push("shared");
      host.window.addEventListener("keydown", bubble);
      host.window.addEventListener("keydown", shared);
      host.window.addEventListener("keydown", shared, true);
      if (removeCapture) host.window.removeEventListener("keydown", shared, true);
      host.fire("keyDown", {key: "A"});

      return log;
    }

    test("is registered twice, and the capture registration runs first", () => {
      expect(sharedListenerLog(false)).toEqual(["shared", "bubble", "shared"]);
    });

    test("removing it with the capture flag leaves the bubble registration", () => {
      expect(sharedListenerLog(true)).toEqual(["bubble", "shared"]);
    });
  });

  test("handleEvent objects are called", () => {
    const host = shimmedKeyHost();
    const log: string[] = [];
    host.window.addEventListener("keydown", {handleEvent: (e: CrShimEvent) => void log.push(e.key)});
    host.fire("keyDown", {key: "A"});

    expect(log).toEqual(["A"]);
  });

  test("stopImmediatePropagation skips later listeners", () => {
    const host = shimmedKeyHost();
    const log: string[] = [];
    host.window.addEventListener("keydown", (e) => {
      log.push("first");
      e.stopImmediatePropagation();
    });
    host.window.addEventListener("keydown", () => log.push("later"));
    host.fire("keyDown", {key: "A"});

    expect(log).toEqual(["first"]);
  });

  test("a listener that throws doesn't break the dispatch chain", () => {
    const host = shimmedKeyHost();
    let secondCalled = false;
    host.window.addEventListener("keydown", () => {
      throw new Error("boom");
    });
    host.window.addEventListener("keydown", () => {
      secondCalled = true;
    });
    host.fire("keyDown", {key: "A"});

    expect(secondCalled).toBe(true);
  });
});
