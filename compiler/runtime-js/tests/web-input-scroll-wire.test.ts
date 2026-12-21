import {describe, expect, test} from "bun:test";

import {domDefaultCounter, firstSent, preventDefaultOn} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo, sentOf, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

async function wheelList() {
  const h = await makeHarness();
  const list = h.create("box", {});
  h.events.length = 0;
  const dom = domDefaultCounter();
  const fireWheel = (init: Record<string, unknown>) => h.stage.fire("wheel", {target: h.el(list), clientX: 5, clientY: 5, ...dom, ...init});

  return {h, list, dom, fireWheel};
}

describe("web host wheel", () => {
  test("line and page deltas are reported in pixels", async () => {
    const {h, fireWheel} = await wheelList();

    fireWheel({deltaX: 0, deltaY: 3, deltaMode: 1});
    fireWheel({deltaX: 1, deltaY: -1, deltaMode: 2});
    fireWheel({deltaX: 7, deltaY: 40, deltaMode: 0});

    expect(sentOf(h, "wheel").map((e) => [e.event.deltaX, e.event.deltaY, e.event.deltaMode])).toEqual([
      [0, 48, 0],
      [800, -600, 0],
      [7, 40, 0],
    ]);
  });

  test("goes to the node under the pointer with its path and keeps the DOM scroll", async () => {
    const {h, list, dom, fireWheel} = await wheelList();

    fireWheel({deltaY: 1});

    expect(firstSent(h, "wheel").path).toEqual(pathTo(h, list));
    expect(dom.count).toBe(0);
  });

  test("a prevented wheel prevents the DOM scroll", async () => {
    const {h, dom, fireWheel} = await wheelList();
    preventDefaultOn(h, "wheel");

    fireWheel({deltaY: 1});

    expect(dom.count).toBe(1);
  });
});

describe("web host scroll", () => {
  test("a scrolled node element sends scroll with its offsets and path", async () => {
    const h = await makeHarness();
    const list = h.create("box", {});
    const el = h.el(list);
    el.scrollLeft = 4;
    el.scrollTop = 120;
    h.events.length = 0;

    h.stage.fire("scroll", {target: el});

    expect(h.events).toEqual([{handle: list, event: {type: "scroll", scrollLeft: 4, scrollTop: 120, path: pathTo(h, list)}}]);
  });

  test("scrolling content under a still cursor moves the hover", async () => {
    const h = await makeHarness();
    const top = h.create("box", {});
    const below = h.create("box", {});
    h.mousemove(top, 10, 10);
    h.events.length = 0;

    h.win.doc.pointTarget = h.el(below);
    h.stage.fire("scroll", {target: h.stage});

    expect(typesOf(h, top)).toEqual(["pointerOut", "pointerLeave"]);
    expect(typesOf(h, below)).toEqual(["pointerOver", "pointerEnter"]);
    expect(h.input.cursorState()).toEqual({visible: true, x: 10, y: 10, hovered: true});
  });

  test("scrolling with the cursor off the stage changes nothing", async () => {
    const h = await makeHarness();
    const top = h.create("box", {});

    h.win.doc.pointTarget = h.el(top);
    h.stage.fire("scroll", {target: h.stage});

    expect(h.events).toEqual([]);
  });
});
