import {describe, expect, test} from "bun:test";

import {domFieldsFromWire} from "../src/reconciler/dom-event-fields.js";

function locationOf(key: string, code: string): unknown {
  return domFieldsFromWire({type: "keyDown", key, code}).location;
}

describe("key location", () => {
  test("puts the left and right modifier keys on their side", () => {
    expect(locationOf("Shift", "ShiftLeft")).toBe(1);
    expect(locationOf("Control", "ControlRight")).toBe(2);
    expect(locationOf("Meta", "MetaLeft")).toBe(1);
  });

  test("puts arrow and bracket keys in the standard location", () => {
    expect(locationOf("ArrowLeft", "ArrowLeft")).toBe(0);
    expect(locationOf("ArrowRight", "ArrowRight")).toBe(0);
    expect(locationOf("[", "BracketLeft")).toBe(0);
    expect(locationOf("]", "BracketRight")).toBe(0);
  });

  test("puts numpad keys in the numpad location", () => {
    expect(locationOf("1", "Numpad1")).toBe(3);
  });
});
