import {describe, expect, test} from "bun:test";

import {rootHandleOf} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

describe("web host pointerDown handlers that change the tree or focus", () => {
  test("a pointerDown handler that moves focus elsewhere keeps it", async () => {
    const h = await makeHarness();
    const button = h.create("box", {});
    const field = h.create("textinput", {value: ""});
    h.input.subscribe((handle, json) => {
      if (handle === button && JSON.parse(json).type === "pointerDown") h.input.focusHandle(field);

      return false;
    });

    h.mousedown(button);

    expect(h.input.focusedNode()?.handle).toBe(field);
  });

  test("a pointerDown handler destroying the pressed node leaves no focus or press on it", async () => {
    const h = await makeHarness();
    const button = h.create("box", {});
    const root = rootHandleOf(h);
    h.input.subscribe((handle, json) => {
      if (handle === button && JSON.parse(json).type === "pointerDown") {
        h.engine.removeChild(root, button);
        h.engine.destroyPrimitive(button);
      }

      return false;
    });
    h.events.length = 0;

    h.mousedown(button);

    expect(typesOf(h, button)).not.toContain("focus");
    expect(h.input.focusedNode()).toBeNull();
  });
});

describe("web host blur handlers that move focus", () => {
  test("the blur handler's focus target wins and gets the last focus event", async () => {
    const h = await makeHarness();
    const a = h.create("box", {});
    const b = h.create("box", {});
    const c = h.create("box", {});
    h.input.focusHandle(a);
    let redirected = false;
    h.input.subscribe((handle, json) => {
      if (!redirected && handle === a && JSON.parse(json).type === "blur") {
        redirected = true;
        h.input.focusHandle(c);
      }

      return false;
    });
    h.events.length = 0;

    h.input.focusHandle(b);

    expect(h.input.focusedNode()?.handle).toBe(c);
    const focusEvents = h.events.filter((e) => e.event.type === "focus").map((e) => e.handle);
    expect(focusEvents).toEqual([c]);
  });
});
