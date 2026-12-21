import {describe, expect, test} from "bun:test";

import {domDefaultCounter, firstSent, handlesOf, preventDefaultOn, rootHandleOf} from "./support/web-input-events.js";
import {installStubWindowPerTest, makeHarness, pathTo, sentOf, typesOf} from "./support/web-input-harness.js";

installStubWindowPerTest();

async function focusedButton(props: Record<string, unknown> = {role: "button"}) {
  const h = await makeHarness();
  const button = h.create("box", props);
  h.input.focusHandle(button);
  h.events.length = 0;

  return {h, button};
}

const ENTER = {key: "Enter", code: "Enter"};
const SPACE = {key: " ", code: "Space"};

describe("web host Enter activation", () => {
  test("Enter clicks a focused role=button after its keyDown, repeats included", async () => {
    const {h, button} = await focusedButton();

    h.keydown(ENTER);
    h.keydown({...ENTER, repeat: true});

    expect(handlesOf(h, "click")).toEqual([button, button]);
    expect(typesOf(h, button).slice(0, 2)).toEqual(["keyDown", "click"]);
  });

  test("the keyboard click has detail 0 and no pointer position", async () => {
    const {h, button} = await focusedButton();

    h.keydown(ENTER);

    expect(firstSent(h, "click")).toMatchObject({detail: 0, button: 0, pointerType: "", x: 0, y: 0, path: pathTo(h, button)});
  });

  test("Enter clicks a focused href node", async () => {
    const {h} = await focusedButton({href: "/a"});

    h.keydown(ENTER);

    expect(sentOf(h, "click")).toHaveLength(1);
  });

  test("a prevented keyDown does not click", async () => {
    const {h} = await focusedButton();
    preventDefaultOn(h, "keyDown");

    h.keydown(ENTER);

    expect(sentOf(h, "click")).toEqual([]);
  });

  test("Enter does not click a disabled button", async () => {
    const {h} = await focusedButton({role: "button", disabled: true});

    h.keydown(ENTER);

    expect(sentOf(h, "click")).toEqual([]);
  });
});

describe("web host Space activation", () => {
  test("Space keeps the page still on keyDown without clicking yet", async () => {
    const {h} = await focusedButton();
    const dom = domDefaultCounter();

    h.keydown({...SPACE, ...dom});

    expect(dom.count).toBe(1);
    expect(sentOf(h, "click")).toEqual([]);
  });

  test("Space clicks on keyUp", async () => {
    const {h, button} = await focusedButton();

    h.keydown(SPACE);
    h.win.fire("keyup", SPACE);

    expect(handlesOf(h, "click")).toEqual([button]);
  });

  test("Space released after focus moved away does not click", async () => {
    const {h} = await focusedButton();
    const other = h.create("box", {role: "button"});

    h.keydown(SPACE);
    h.input.focusHandle(other);
    h.win.fire("keyup", SPACE);

    expect(sentOf(h, "click")).toEqual([]);
  });
});

describe("web host context menu keys", () => {
  test("the ContextMenu key and Shift+F10 send contextMenu to the focused node", async () => {
    const {h, button} = await focusedButton();

    h.keydown({key: "ContextMenu", code: "ContextMenu"});
    h.keydown({key: "F10", code: "F10", shiftKey: true});

    expect(handlesOf(h, "contextMenu")).toEqual([button, button]);
    expect(firstSent(h, "contextMenu")).toMatchObject({detail: 0, pointerType: "", path: pathTo(h, button)});
  });

  test("the DOM contextmenu that follows the key is swallowed", async () => {
    const {h, button} = await focusedButton();
    preventDefaultOn(h, "contextMenu");
    const dom = domDefaultCounter();

    h.keydown({key: "ContextMenu", code: "ContextMenu"});
    h.win.doc.fire("contextmenu", {target: h.win.doc.body, ...dom});

    expect(handlesOf(h, "contextMenu")).toEqual([button]);
    expect(dom.count).toBe(1);
  });

  test("the ContextMenu key with nothing focused goes to the root", async () => {
    const h = await makeHarness();
    h.events.length = 0;

    h.keydown({key: "ContextMenu", code: "ContextMenu"});

    expect(handlesOf(h, "contextMenu")).toEqual([rootHandleOf(h)]);
  });
});
