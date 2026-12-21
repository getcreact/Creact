import {describe, expect, test} from "bun:test";

import {installEventListenerShim} from "../src/globals/event-listeners.js";
import {FakeKeyHost, shimmedKeyHost} from "./support/window-shim-host.js";

const ignore = (): void => {};

describe("the window shim's host input subscription", () => {
  test("is taken once for several key listeners", () => {
    const host = shimmedKeyHost();
    host.window.addEventListener("keydown", ignore);
    host.window.addEventListener("keyup", ignore);

    expect(host.activeSubscriptions).toBe(1);
  });

  test("is kept while any key listener remains", () => {
    const host = shimmedKeyHost();
    host.window.addEventListener("keydown", ignore);
    host.window.addEventListener("keyup", ignore);
    host.window.removeEventListener("keydown", ignore);

    expect(host.activeSubscriptions).toBe(1);
  });

  test("is released when the last key listener goes", () => {
    const host = shimmedKeyHost();
    host.window.addEventListener("keydown", ignore);
    host.window.addEventListener("keyup", ignore);
    host.window.removeEventListener("keydown", ignore);
    host.window.removeEventListener("keyup", ignore);

    expect(host.activeSubscriptions).toBe(0);
  });

  test("is taken again by a key listener added after release", () => {
    const host = shimmedKeyHost();
    host.window.addEventListener("keydown", ignore);
    host.window.removeEventListener("keydown", ignore);
    host.window.addEventListener("keydown", ignore);

    expect(host.activeSubscriptions).toBe(1);
  });

  test("is released when an aborted signal detaches the last listener", () => {
    const host = shimmedKeyHost();
    const controller = new AbortController();
    host.window.addEventListener("keydown", ignore, {signal: controller.signal});
    controller.abort();

    expect(host.activeSubscriptions).toBe(0);
  });

  describe("after the host input changes", () => {
    function switchInputs(): {first: FakeKeyHost; second: FakeKeyHost; keys: string[]; late: (e: {key: string}) => void} {
      const first = new FakeKeyHost();
      const second = new FakeKeyHost();
      installEventListenerShim(first.g);
      const keys: string[] = [];
      const late = (e: {key: string}): void => void keys.push(e.key);
      first.window.addEventListener("keydown", ignore);
      first.g.__cr_input = second.g.__cr_input;
      first.window.addEventListener("keydown", late);

      return {first, second, keys, late};
    }

    test("a new key listener moves the subscription to the new input", () => {
      const {first, second} = switchInputs();

      expect([first.activeSubscriptions, second.activeSubscriptions]).toEqual([0, 1]);
    });

    test("key events from the new input reach the listeners", () => {
      const {second, keys} = switchInputs();
      second.fire("keyDown", {key: "B"});

      expect(keys).toEqual(["B"]);
    });

    test("removing every listener releases the new input", () => {
      const {first, second, late} = switchInputs();
      first.window.removeEventListener("keydown", ignore);
      first.window.removeEventListener("keydown", late);

      expect(second.activeSubscriptions).toBe(0);
    });
  });
});

describe("document.hidden without a native window state", () => {
  test("follows the host once it has been read, with no window listener", () => {
    const host = shimmedKeyHost();
    expect(host.document.hidden).toBe(false);
    host.fireVisibility(true);

    expect(host.document.hidden).toBe(true);
  });

  test("keeps following the host after the last window listener goes", () => {
    const host = shimmedKeyHost();
    expect(host.document.hidden).toBe(false);
    host.window.addEventListener("keydown", ignore);
    host.window.removeEventListener("keydown", ignore);
    host.fireVisibility(true);

    expect(host.document.hidden).toBe(true);
  });
});
