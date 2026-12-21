/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";
import {ContinuousEventPriority, DiscreteEventPriority} from "react-reconciler/constants.js";

import {SUPPORTED_EVENT_PROPS} from "../src/reconciler/event-specs.js";
import {getCurrentEventPriority, priorityForEvent} from "../src/reconciler/event-priority.js";
import {engine, input, installJsonHostPerTest} from "./support/json-host.js";
import {createTestRoot} from "./support/render.js";

installJsonHostPerTest();

const CONTINUOUS_PROPS = [
  "onPointerMove",
  "onPointerOver",
  "onPointerOut",
  "onPointerEnter",
  "onPointerLeave",
  "onMouseMove",
  "onMouseOver",
  "onMouseOut",
  "onMouseEnter",
  "onMouseLeave",
  "onWheel",
  "onScroll",
];

async function prioritiesSeenBy(wireTypes: readonly string[], props: readonly string[]): Promise<Record<string, number>> {
  const seen = new Map<string, number>();
  const handlers = Object.fromEntries(props.map((prop) => [prop, () => void seen.set(prop, getCurrentEventPriority())]));
  const root = await createTestRoot();
  await act(async () => {
    root.render(<box {...handlers} />);
  });
  const box = engine.handleFor("box");
  act(() => {
    for (const type of wireTypes) input.send(box, {type, x: 1, y: 1, deltaY: 1, path: [box]});
  });
  act(() => root.unmount());

  return Object.fromEntries(seen);
}

describe("event priority", () => {
  test("the continuous props are real event props", () => {
    expect(CONTINUOUS_PROPS.filter((prop) => !SUPPORTED_EVENT_PROPS.has(prop))).toEqual([]);
  });

  test.each(CONTINUOUS_PROPS.map((prop) => prop.slice(2).toLowerCase()))("the DOM type %s gets the continuous priority", (type) => {
    expect(priorityForEvent(type)).toBe(ContinuousEventPriority);
  });

  test.each(["click", "pointerdown", "pointerup", "keydown", "input", "change"])("the DOM type %s gets the discrete priority", (type) => {
    expect(priorityForEvent(type)).toBe(DiscreteEventPriority);
  });

  test("handlers of routed move, hover, wheel and scroll events run at the continuous priority", async () => {
    const seen = await prioritiesSeenBy(["pointerMove", "pointerOver", "pointerOut", "pointerEnter", "pointerLeave", "wheel", "scroll"], CONTINUOUS_PROPS);

    expect(seen).toEqual(Object.fromEntries(CONTINUOUS_PROPS.map((prop) => [prop, ContinuousEventPriority])));
  });

  test("handlers of routed press, click and key events run at the discrete priority", async () => {
    const props = ["onPointerDown", "onMouseDown", "onPointerUp", "onClick", "onKeyDown"];
    const seen = await prioritiesSeenBy(["pointerDown", "pointerUp", "click", "keyDown"], props);

    expect(seen).toEqual(Object.fromEntries(props.map((prop) => [prop, DiscreteEventPriority])));
  });
});
