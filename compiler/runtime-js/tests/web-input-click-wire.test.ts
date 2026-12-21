import {describe, expect, test} from "bun:test";

import {domDefaultCounter, firstSent, handlesOf, preventDefaultOn} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo, sentOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

describe("web host clicks", () => {
  test("the primary button clicks and other buttons aux-click", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});
    h.events.length = 0;

    for (const button of [0, 2]) {
      h.mousedown(panel, {button});
      h.mouseup(panel, {button});
    }

    const clicks = h.events.filter((e) => e.handle === panel && ["click", "auxClick"].includes(e.event.type)).map((e) => [e.event.type, e.event.button]);
    expect(clicks).toEqual([
      ["click", 0],
      ["auxClick", 2],
    ]);
  });

  test("the click whose detail is 2 is followed by doubleClick", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});

    for (const detail of [1, 2]) {
      h.mousedown(panel, {detail});
      h.mouseup(panel, {detail});
    }

    const clicks = h.events.filter((e) => ["click", "doubleClick"].includes(e.event.type)).map((e) => [e.event.type, e.event.detail]);
    expect(clicks).toEqual([
      ["click", 1],
      ["click", 2],
      ["doubleClick", 2],
    ]);
    expect(firstSent(h, "doubleClick").path).toEqual(pathTo(h, panel));
  });

  test("pressing one child and releasing on its sibling clicks their shared parent", async () => {
    const h = await makeHarness();
    const button = h.create("box", {});
    const icon = h.child(button, "box", {});
    const label = h.child(button, "text", {});
    h.events.length = 0;

    h.mousedown(icon);
    h.mouseup(label);

    expect(handlesOf(h, "click")).toEqual([button]);
  });

  test("disabled nodes and their descendants get no click, auxClick or doubleClick", async () => {
    const h = await makeHarness();
    const button = h.create("box", {role: "button", disabled: true});
    const label = h.child(button, "text", {});
    h.events.length = 0;

    for (const [target, pressed] of [
      [button, 0],
      [label, 0],
      [label, 1],
    ] as const) {
      h.mousedown(target, {button: pressed, detail: 2});
      h.mouseup(target, {button: pressed, detail: 2});
    }

    expect(sentOf(h, "pointerDown")).toHaveLength(3);
    expect(sentOf(h, "click")).toEqual([]);
    expect(sentOf(h, "auxClick")).toEqual([]);
    expect(sentOf(h, "doubleClick")).toEqual([]);
  });

  test("pressing a disabled node does not focus it", async () => {
    const h = await makeHarness();
    const button = h.create("box", {role: "button", disabled: true});

    h.mousedown(button);

    expect(h.input.focusedNode()).toBeNull();
  });
});

describe("web host context menu", () => {
  async function pressedSecondary() {
    const h = await makeHarness();
    const panel = h.create("box", {});
    h.mousedown(panel, {button: 2});
    h.mouseup(panel, {button: 2});
    const dom = domDefaultCounter();
    const fireContextMenu = () => h.win.doc.fire("contextmenu", {target: h.el(panel), clientX: 5, clientY: 5, button: 2, ...dom});

    return {h, panel, dom, fireContextMenu};
  }

  test("a secondary press aux-clicks without clicking", async () => {
    const {h} = await pressedSecondary();

    expect(sentOf(h, "auxClick").map((e) => e.event.button)).toEqual([2]);
    expect(sentOf(h, "click")).toEqual([]);
  });

  test("the DOM contextmenu becomes contextMenu on the target and keeps the DOM default", async () => {
    const {h, panel, dom, fireContextMenu} = await pressedSecondary();

    fireContextMenu();

    expect(handlesOf(h, "contextMenu")).toEqual([panel]);
    expect(firstSent(h, "contextMenu")).toMatchObject({button: 2, detail: 1, path: pathTo(h, panel)});
    expect(dom.count).toBe(0);
  });

  test("a prevented contextMenu prevents the DOM menu", async () => {
    const {h, dom, fireContextMenu} = await pressedSecondary();
    preventDefaultOn(h, "contextMenu");

    fireContextMenu();

    expect(dom.count).toBe(1);
  });

  test("contextmenu outside the stage is ignored", async () => {
    const h = await makeHarness();
    h.events.length = 0;

    h.win.doc.fire("contextmenu", {target: h.win.doc.body, clientX: 5, clientY: 5});

    expect(h.events).toEqual([]);
  });
});
