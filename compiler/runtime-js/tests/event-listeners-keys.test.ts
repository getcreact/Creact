import {describe, expect, test} from "bun:test";

import {InputVerdict} from "../src/reconciler/event-types.js";
import {type CrShimEvent, shimmedKeyHost} from "./support/window-shim-host.js";

function keyDownsSeen(...payloads: Record<string, unknown>[]): CrShimEvent[] {
  const host = shimmedKeyHost();
  const events: CrShimEvent[] = [];
  host.window.addEventListener("keydown", (e) => events.push(e));
  for (const payload of payloads) host.fire("keyDown", payload);

  return events;
}

describe("window key events from the host", () => {
  test("keydown listeners receive the type, key, code and shift flag", () => {
    const events = keyDownsSeen({key: "Escape", code: "Escape", shift: false}, {key: "A", code: "KeyA", shift: true});

    expect(events.map(({type, key, code, shiftKey}) => ({type, key, code, shiftKey}))).toEqual([
      {type: "keydown", key: "Escape", code: "Escape", shiftKey: false},
      {type: "keydown", key: "A", code: "KeyA", shiftKey: true},
    ]);
  });

  test("keyup dispatches to keyup listeners only", () => {
    const host = shimmedKeyHost();
    let downCount = 0;
    let upCount = 0;
    host.window.addEventListener("keydown", () => downCount++);
    host.window.addEventListener("keyup", () => upCount++);
    host.fire("keyDown", {key: "X"});
    host.fire("keyUp", {key: "X"});
    host.fire("keyUp", {key: "Y"});

    expect([downCount, upCount]).toEqual([1, 2]);
  });

  test("a keydown carries the ctrl, alt and meta modifier flags", () => {
    const [event] = keyDownsSeen({key: "F3", ctrl: true, alt: false, meta: true});

    expect([event?.ctrlKey, event?.altKey, event?.metaKey]).toEqual([true, false, true]);
  });

  test("getModifierState reads the modifier bits, or none when there are none", () => {
    const seen = keyDownsSeen({key: "A", mods: 17}, {key: "A", shift: false}).map((e) => [e.getModifierState("Shift"), e.getModifierState("CapsLock")]);

    expect(seen).toEqual([
      [true, true],
      [false, false],
    ]);
  });

  test("a keydown listener's preventDefault reaches the host as a default-prevented verdict", () => {
    const host = shimmedKeyHost();
    host.window.addEventListener("keydown", (e) => {
      if (e.key === "Tab") e.preventDefault();
    });

    expect(host.fire("keyDown", {key: "Tab"})).toBe(InputVerdict.DefaultPrevented);
  });

  test("a keydown nobody prevents reports a zero verdict", () => {
    const host = shimmedKeyHost();
    host.window.addEventListener("keydown", () => {});

    expect(host.fire("keyDown", {key: "A"})).toBe(0);
  });

  test("a stopPropagation in a key listener leaves the default allowed", () => {
    const host = shimmedKeyHost();
    host.window.addEventListener("keydown", (e) => e.stopPropagation());

    expect(host.fire("keyDown", {key: "A"})).toBe(0);
  });

  test("resize and focus listeners are accepted and do not hear key events", () => {
    const host = shimmedKeyHost();
    let fired = false;
    host.window.addEventListener("resize", () => {
      fired = true;
    });
    host.window.addEventListener("focus", () => {
      fired = true;
    });
    host.fire("keyDown", {key: "A"});

    expect(fired).toBe(false);
  });
});
