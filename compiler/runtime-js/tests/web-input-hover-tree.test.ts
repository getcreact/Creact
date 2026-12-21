import {describe, expect, test} from "bun:test";

import {installStubWindowPerTest, makeHarness, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

function installManualFrames(): () => void {
  const frames: (() => void)[] = [];
  const g = globalThis as unknown as Record<string, unknown>;
  g.requestAnimationFrame = (callback: () => void) => frames.push(callback);
  g.cancelAnimationFrame = () => {};

  return () => {
    for (const frame of frames.splice(0)) frame();
  };
}

async function hoveredChildOfPanel() {
  const h = await makeHarness();
  const panel = h.create("box", {});
  const elsewhere = h.create("box", {});
  const child = h.child(panel, "box", {});
  h.mousemove(child, 5, 5);
  h.events.length = 0;

  return {h, panel, elsewhere, child};
}

describe("web host hover after the tree changes under a still cursor", () => {
  test("a node appearing under the cursor gets pointerOver and pointerEnter on the next frame", async () => {
    const runFrame = installManualFrames();
    const h = await makeHarness();
    const panel = h.create("box", {});
    h.mousemove(panel, 5, 5);
    h.events.length = 0;

    const popup = h.child(panel, "box", {});
    h.win.doc.pointTarget = h.el(popup);
    runFrame();

    expect(typesOf(h, popup)).toEqual(["pointerOver", "pointerEnter"]);
  });

  test("a frame without tree changes does not hit-test again", async () => {
    const runFrame = installManualFrames();
    const h = await makeHarness();
    const panel = h.create("box", {});
    const other = h.create("box", {});
    h.mousemove(panel, 5, 5);
    runFrame();
    h.events.length = 0;

    h.win.doc.pointTarget = h.el(other);
    runFrame();

    expect(h.events).toEqual([]);
  });
});

describe("web host hover after the hovered node is removed", () => {
  test("destroying the hovered child keeps the parent hovered until the pointer leaves it", async () => {
    const {h, panel, elsewhere, child} = await hoveredChildOfPanel();

    h.engine.removeChild(panel, child);
    h.engine.destroyPrimitive(child);
    h.mousemove(elsewhere, 50, 50);

    expect(typesOf(h, panel)).toEqual(["pointerOut", "pointerLeave"]);
    expect(typesOf(h, elsewhere)).toEqual(["pointerOver", "pointerEnter", "pointerMove"]);
  });

  test("detaching the hovered child leaves it and later leaves the parent", async () => {
    const {h, panel, elsewhere, child} = await hoveredChildOfPanel();

    h.engine.removeChild(panel, child);
    h.mousemove(elsewhere, 50, 50);

    expect(typesOf(h, child)).toEqual(["pointerLeave"]);
    expect(typesOf(h, panel)).toEqual(["pointerOut", "pointerLeave"]);
  });
});
