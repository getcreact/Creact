import {describe, expect, test} from "bun:test";

import {installStubWindowPerTest, makeHarness} from "./support/web-input-harness.js";

installStubWindowPerTest();

describe("web host cursor state", () => {
  test("starts hidden at the origin", async () => {
    const h = await makeHarness();

    expect(h.input.cursorState()).toEqual({visible: false, x: 0, y: 0, hovered: false});
  });

  test("mousemove reports the live stage position", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});

    h.mousemove(panel, 12, 7);
    expect(h.input.cursorState()).toEqual({visible: true, x: 12, y: 7, hovered: true});

    h.mousemove(panel, 31, 19);
    expect(h.input.cursorState()).toEqual({visible: true, x: 31, y: 19, hovered: true});
  });

  test("the reported position is divided by the stage scale", async () => {
    const h = await makeHarness(2);
    const panel = h.create("box", {});

    h.mousemove(panel, 12, 8);

    expect(h.input.cursorState()).toEqual({visible: true, x: 6, y: 4, hovered: true});
  });

  test("mouseleave hides the cursor and clears hover", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});

    h.mousemove(panel, 12, 7);
    h.mouseleave(12, 7);

    expect(h.input.cursorState()).toEqual({visible: false, x: 12, y: 7, hovered: false});
  });
});
