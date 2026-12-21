import {describe, expect, test} from "bun:test";

import {domDefaultCounter, firstSent, lastSent, preventDefaultOn, rootHandleOf} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

async function focusedPanel() {
  const h = await makeHarness();
  const panel = h.create("box", {tabIndex: 0});
  h.mousedown(panel);
  h.events.length = 0;

  return {h, panel};
}

describe("web host keyDown", () => {
  test("carries the W3C key and code, the SDL legacy names, mods and the path", async () => {
    const {h, panel} = await focusedPanel();

    h.keydown({key: " ", code: "Space", shiftKey: true});

    expect(firstSent(h, "keyDown")).toMatchObject({key: " ", code: "Space", legacyKey: "Space", legacyCode: "Space", mods: 1, repeat: false, path: pathTo(h, panel)});
  });

  test("has no separate shift flag", async () => {
    const {h} = await focusedPanel();

    h.keydown({key: " ", code: "Space", shiftKey: true});

    expect(firstSent(h, "keyDown").shift).toBeUndefined();
  });

  test("names the numpad Enter by its SDL legacy key", async () => {
    const {h} = await focusedPanel();

    h.keydown({key: "Enter", code: "NumpadEnter"});

    expect(lastSent(h, "keyDown")).toMatchObject({key: "Enter", code: "NumpadEnter", legacyKey: "Keypad Enter"});
  });

  test("a held key reports repeat", async () => {
    const {h} = await focusedPanel();

    h.keydown({key: "a", code: "KeyA", repeat: true});

    expect(firstSent(h, "keyDown").repeat).toBe(true);
  });

  test("mods packs every modifier, CapsLock and NumLock included", async () => {
    const h = await makeHarness();
    h.events.length = 0;
    const locks = new Set(["CapsLock", "NumLock"]);

    h.keydown({key: "A", code: "KeyA", shiftKey: true, ctrlKey: true, altKey: true, metaKey: true, getModifierState: (key: string) => locks.has(key)});

    expect(firstSent(h, "keyDown")).toMatchObject({mods: 1 | 2 | 4 | 8 | 16 | 32, legacyKey: "A"});
  });

  test("a printable key with nothing focused goes to the root without synthesised textInput", async () => {
    const h = await makeHarness();
    h.events.length = 0;

    h.keydown({key: "a", code: "KeyA"});

    expect(typesOf(h, rootHandleOf(h))).toEqual(["keyDown"]);
  });
});

describe("web host Tab", () => {
  async function tabFromField() {
    const h = await makeHarness();
    const field = h.create("textinput", {});
    h.mousedown(field);
    const dom = domDefaultCounter();
    const pressTab = () => h.keydown({key: "Tab", code: "Tab", ...dom});

    return {h, field, dom, pressTab};
  }

  test("the browser keeps Tab when no keyDown handler prevents it", async () => {
    const {h, field, dom, pressTab} = await tabFromField();

    pressTab();

    expect(dom.count).toBe(0);
    expect(h.input.focusedNode()?.handle).toBe(field);
  });

  test("a prevented keyDown prevents the browser Tab", async () => {
    const {h, field, dom, pressTab} = await tabFromField();
    preventDefaultOn(h, "keyDown");

    pressTab();

    expect(dom.count).toBe(1);
    expect(h.input.focusedNode()?.handle).toBe(field);
  });
});
