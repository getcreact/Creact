import {describe, expect, test} from "bun:test";

import {firstSent, handlesOf, rootHandleOf} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo, sentOf, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

async function nestedBoxes() {
  const h = await makeHarness();
  const root = rootHandleOf(h);
  const outer = h.create("box", {});
  const inner = h.child(outer, "box", {});
  h.el(root).rect = {left: 0, top: 0, width: 400, height: 300};
  h.el(outer).rect = {left: 10, top: 20, width: 200, height: 100};
  h.el(inner).rect = {left: 30, top: 40, width: 50, height: 25};
  h.events.length = 0;

  return {h, root, outer, inner};
}

async function hoveredBoxes() {
  const h = await makeHarness();
  const a = h.create("box", {});
  const b = h.create("box", {});
  const bChild = h.child(b, "box", {});
  h.mousemove(a, 5, 5);
  h.events.length = 0;

  return {h, a, b, bChild};
}

describe("web host pointerDown", () => {
  test("goes once to the target with the path up to the root", async () => {
    const {h, root, outer, inner} = await nestedBoxes();

    h.mousedown(inner);

    expect(handlesOf(h, "pointerDown")).toEqual([inner]);
    expect(firstSent(h, "pointerDown").path).toEqual([inner, outer, root]);
  });

  test("carries the position, buttons, modifiers and a local box per path node", async () => {
    const {h, inner} = await nestedBoxes();

    h.stage.fire("mousedown", {target: h.el(inner), clientX: 35, clientY: 45, button: 0, buttons: 1, detail: 1, shiftKey: true, timeStamp: 12.5});

    expect(firstSent(h, "pointerDown")).toMatchObject({
      x: 35,
      y: 45,
      localX: 5,
      localY: 5,
      tw: 50,
      th: 25,
      button: 0,
      buttons: 1,
      detail: 1,
      pointerId: 1,
      pointerType: "mouse",
      pressure: 0.5,
      mods: 1,
      t: 12.5,
      local: [5, 5, 50, 25, 25, 25, 200, 100, 35, 45, 400, 300],
    });
  });
});

describe("web host pointerMove", () => {
  test("bubbles from the hovered leaf and echoes to the pressed node with a cut path", async () => {
    const h = await makeHarness();
    const root = rootHandleOf(h);
    const left = h.create("box", {});
    const pressed = h.child(left, "box", {});
    const right = h.create("box", {});
    h.mousedown(pressed);
    h.events.length = 0;

    h.mousemove(right, 60, 6);

    const moves = sentOf(h, "pointerMove");
    expect(moves.map((e) => [e.handle, e.event.path, e.event.echo])).toEqual([
      [right, [right, root], undefined],
      [pressed, [pressed, left], true],
    ]);
    expect(moves[1]?.event.local).toHaveLength(8);
  });

  test("a press on an ancestor of the hovered node is reached by bubbling only", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});
    const child = h.child(panel, "box", {});
    h.mousedown(panel);
    h.events.length = 0;

    h.mousemove(child, 6, 6);

    expect(handlesOf(h, "pointerMove")).toEqual([child]);
  });
});

describe("web host hover transitions", () => {
  test("a hovered-leaf change sends pointerOut, leaves, pointerOver, then enters", async () => {
    const {h, a, b, bChild} = await hoveredBoxes();

    h.mousemove(bChild, 5, 5);

    const order = h.events.filter((e) => e.event.type !== "pointerMove").map((e) => [e.event.type, e.handle]);
    expect(order).toEqual([
      ["pointerOut", a],
      ["pointerLeave", a],
      ["pointerOver", bChild],
      ["pointerEnter", b],
      ["pointerEnter", bChild],
    ]);
  });

  test("pointerOut and pointerOver name each other as relatedTarget and carry their path", async () => {
    const {h, a, bChild} = await hoveredBoxes();

    h.mousemove(bChild, 5, 5);

    expect(firstSent(h, "pointerOut")).toMatchObject({relatedTarget: bChild, path: pathTo(h, a)});
    expect(firstSent(h, "pointerOver")).toMatchObject({relatedTarget: a, path: pathTo(h, bChild)});
  });

  test("pointerEnter and pointerLeave carry no path", async () => {
    const {h, bChild} = await hoveredBoxes();

    h.mousemove(bChild, 5, 5);

    expect(firstSent(h, "pointerEnter").path).toBeUndefined();
    expect(firstSent(h, "pointerLeave").path).toBeUndefined();
  });

  test("leaving the stage sends pointerOut with relatedTarget 0", async () => {
    const {h} = await hoveredBoxes();

    h.mouseleave(5, 5);

    expect(firstSent(h, "pointerOut").relatedTarget).toBe(0);
  });
});

describe("web host pointer end", () => {
  test("pointercancel ends the press on the pressed node, so no click follows", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});
    h.mousedown(panel);
    h.events.length = 0;

    h.stage.fire("pointercancel", {target: h.el(panel), clientX: 5, clientY: 5, pointerType: "touch"});
    h.mouseup(panel);

    expect(typesOf(h, panel)).toEqual(["pointerCancel", "pointerUp"]);
    expect(firstSent(h, "pointerCancel").path).toEqual(pathTo(h, panel));
  });

  test("lifting a touch ends the hover it started", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});
    const at = {target: h.el(panel), clientX: 5, clientY: 5, button: 0};

    h.stage.fire("pointerdown", {...at, pointerType: "touch"});
    h.stage.fire("mousemove", at);
    h.stage.fire("mousedown", at);
    h.stage.fire("mouseup", at);

    expect(typesOf(h, panel).slice(-3)).toEqual(["click", "pointerOut", "pointerLeave"]);
    expect(h.input.cursorState().hovered).toBe(false);
  });

  test("a mouse press keeps its hover", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});
    const at = {target: h.el(panel), clientX: 5, clientY: 5, button: 0};

    h.stage.fire("pointerdown", {...at, pointerType: "mouse"});
    h.stage.fire("mousedown", at);
    h.stage.fire("mouseup", at);

    expect(h.input.cursorState().hovered).toBe(true);
  });
});
