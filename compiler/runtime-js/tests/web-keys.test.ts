import {describe, expect, test} from "bun:test";

import {sdlCodeName, sdlKeyName} from "../src/web/keys.js";

describe("SDL key naming", () => {
  test("arrows drop the Arrow prefix", () => {
    expect(sdlKeyName("ArrowDown", "ArrowDown")).toBe("Down");
    expect(sdlCodeName("ArrowLeft", "ArrowLeft")).toBe("Left");
  });

  test("letters are uppercase in both fields", () => {
    expect(sdlKeyName("a", "KeyA")).toBe("A");
    expect(sdlCodeName("a", "KeyA")).toBe("A");
    expect(sdlKeyName("A", "KeyA")).toBe("A");
  });

  test.each([
    ["Enter", "Enter", "Return"],
    [" ", "Space", "Space"],
    ["PageUp", "PageUp", "PageUp"],
    ["Escape", "Escape", "Escape"],
    ["Shift", "ShiftLeft", "Left Shift"],
  ])("the named key %p on %s is %p", (key, code, name) => {
    expect(sdlKeyName(key, code)).toBe(name);
  });

  test.each(["PageUp", "PageDown", "CapsLock", "ScrollLock"])("%s keeps its SDL3 name from either field", (name) => {
    expect(sdlKeyName(name, name)).toBe(name);
    expect(sdlCodeName(name, name)).toBe(name);
    expect(sdlKeyName(name, "")).toBe(name);
  });

  test("a shifted digit or symbol reports the character it types, like the engine", () => {
    expect(sdlKeyName("!", "Digit1", true)).toBe("!");
    expect(sdlKeyName("?", "Slash", true)).toBe("?");
    expect(sdlKeyName(" ", "Space", true)).toBe("Space");
    expect(sdlCodeName("?", "Slash")).toBe("/");
  });

  test("unshifted digits and punctuation follow the physical key", () => {
    expect(sdlKeyName("!", "Digit1")).toBe("1");
    expect(sdlKeyName(":", "Semicolon")).toBe(";");
    expect(sdlCodeName("!", "Digit1")).toBe("1");
    expect(sdlCodeName(":", "Semicolon")).toBe(";");
  });

  test.each([
    ["a", "KeyQ", "A", "Q"],
    ["z", "KeyW", "Z", "W"],
    ["Q", "KeyA", "Q", "A"],
  ])("key %p on %s follows the layout (%s) while code follows the physical key (%s)", (key, code, keyName, codeName) => {
    expect(sdlKeyName(key, code)).toBe(keyName);
    expect(sdlCodeName(key, code)).toBe(codeName);
  });
});
