/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {creactDocument} from "../src/dom/document.js";
import type {CrElement} from "../src/dom/element.js";
import {$, el, input, installDomElementHarness, mount, rerender, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

function idOf(target: unknown): string {
  return (target as CrElement).id;
}

describe("element listeners", () => {
  beforeEach(async () => {
    await mount(rowsPage());
  });

  test("capture runs top-down, then target, then bubble; the document last", () => {
    const order: string[] = [];
    const documentListener = () => order.push("document");
    creactDocument.addEventListener("pointerdown", documentListener);
    $("page").addEventListener("pointerdown", () => order.push("page capture"), {capture: true});
    $("page").addEventListener("pointerdown", () => order.push("page bubble"));
    $("c").addEventListener("pointerdown", (e) => order.push(`target ${idOf(e.target)} ${idOf(e.currentTarget)} ${e.clientX}`));

    try {
      input.bubble([handleById("c"), handleById("scroller"), handleById("page")], {type: "pointerDown", x: 12, y: 3, button: 0});
    } finally {
      creactDocument.removeEventListener("pointerdown", documentListener);
    }

    expect(order).toEqual(["page capture", "target c c 12", "page bubble", "document"]);
  });

  test("an ancestor's own motion event arrives after its child's identical bubbled one, without the wire seq", () => {
    const seen: [string, boolean][] = [];
    $("scroller").addEventListener("transitionend", (e) => seen.push([idOf(e.target), "seq" in e]));
    const ended = {type: "transitionend", propertyName: "opacity", elapsedTime: 0.2};

    input.bubble([handleById("c"), handleById("scroller"), handleById("page")], {...ended, seq: 1});
    input.bubble([handleById("scroller"), handleById("page")], {...ended, seq: 2});

    expect(seen).toEqual([
      ["c", false],
      ["scroller", false],
    ]);
  });

  test("stopPropagation stops later listeners", () => {
    const seen: string[] = [];
    $("c").addEventListener("click", (e) => e.stopPropagation());
    $("page").addEventListener("click", () => seen.push("page"));
    input.send(handleById("c"), {type: "click", button: 0});

    expect(seen).toEqual([]);
  });

  test("stopPropagation stops the engine's bubble", () => {
    $("c").addEventListener("click", (e) => e.stopPropagation());

    expect(input.send(handleById("c"), {type: "click", button: 0}) & 1).toBe(1);
  });

  test("a once listener runs once", () => {
    let calls = 0;
    $("c").addEventListener("keydown", () => calls++, {once: true});
    input.send(handleById("c"), {type: "keyDown", key: "a"});
    input.send(handleById("c"), {type: "keyDown", key: "a"});

    expect(calls).toBe(1);
  });

  test("a once listener holds an input subscription until it has run", () => {
    const before = input.count;
    $("c").addEventListener("keydown", () => {}, {once: true});
    const whileWaiting = input.count;
    input.send(handleById("c"), {type: "keyDown", key: "a"});

    expect([whileWaiting, input.count]).toEqual([before + 1, before]);
  });

  test("removeEventListener detaches the listener", () => {
    let calls = 0;
    const listener = () => calls++;
    $("c").addEventListener("keydown", listener);
    $("c").removeEventListener("keydown", listener);
    input.send(handleById("c"), {type: "keyDown", key: "b"});

    expect(calls).toBe(0);
  });
});

test("unmounting a node drops its listeners and the input subscription they held", async () => {
  const page = (withChild: boolean) => el("div", {id: "page"}, withChild ? el("div", {id: "x"}) : null);
  await mount(page(true));
  const before = input.count;
  $("x").addEventListener("keydown", () => {});
  expect(input.count).toBe(before + 1);

  await rerender(page(false));

  expect(input.count).toBe(before);
});

describe("dispatchEvent", () => {
  let clicks: string[];

  beforeEach(async () => {
    clicks = [];
    await mount(el("div", {id: "outer", onClick: () => clicks.push("react outer")}, el("button", {id: "inner", onClick: () => clicks.push("react inner")})));
    $("outer").addEventListener("click", () => clicks.push("listener outer"));
  });

  test("runs listeners and React handlers along the path", () => {
    $("inner").dispatchEvent({type: "click", bubbles: true});

    expect(clicks).toEqual(["react inner", "listener outer", "react outer"]);
  });

  test("returns true when nothing prevents the event", () => {
    expect($("inner").dispatchEvent({type: "click", bubbles: true})).toBe(true);
  });

  test("returns true for a non-bubbling custom event nobody handles", () => {
    expect($("inner").dispatchEvent({type: "custom", bubbles: false})).toBe(true);
  });

  test("click() reaches the same listeners and handlers", () => {
    $("inner").click();

    expect(clicks).toEqual(["react inner", "listener outer", "react outer"]);
  });
});

describe("listener order on the target", () => {
  beforeEach(async () => {
    await mount(rowsPage());
  });

  function pressKey(): void {
    input.send(handleById("c"), {type: "keyDown", key: "a"});
  }

  test("capture listeners on the target run before its bubble listeners", () => {
    const order: string[] = [];
    $("c").addEventListener("keydown", (e) => order.push(`bubble ${e.eventPhase}`));
    $("c").addEventListener("keydown", (e) => order.push(`capture ${e.eventPhase}`), {capture: true});
    pressKey();

    expect(order).toEqual(["capture 2", "bubble 2"]);
  });

  test("stopPropagation in a capture listener on the target skips its bubble listeners", () => {
    const order: string[] = [];
    $("c").addEventListener("keydown", () => order.push("bubble"));
    $("c").addEventListener(
      "keydown",
      (e) => {
        order.push("capture");
        e.stopPropagation();
      },
      {capture: true},
    );
    pressKey();

    expect(order).toEqual(["capture"]);
  });

  test("a listener removed by an earlier listener of the same dispatch does not run", () => {
    const order: string[] = [];
    const second = () => order.push("second");
    $("c").addEventListener("keydown", () => {
      order.push("first");
      $("c").removeEventListener("keydown", second);
    });
    $("c").addEventListener("keydown", second);
    pressKey();

    expect(order).toEqual(["first"]);
  });
});
