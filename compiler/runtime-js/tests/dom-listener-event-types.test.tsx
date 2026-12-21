/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import type {CrElement} from "../src/dom/element.js";
import {$, input, installDomElementHarness, mount, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

const POINTER_AT = {x: 5, y: 5, localX: 1, localY: 1, button: -1, pointerId: 1, pointerType: "mouse"};

const HOVER_TYPES = ["pointerover", "mouseover", "pointerout", "mouseout", "pointerenter", "mouseenter", "pointerleave", "mouseleave"];

function idOf(target: unknown): string {
  return target ? (target as CrElement).id : "-";
}

function pathFrom(id: string): number[] {
  return [handleById(id), handleById("scroller"), handleById("page")];
}

function listenOnPage(types: readonly string[]): string[] {
  const got: string[] = [];
  for (const type of types) $("page").addEventListener(type, (e) => got.push(`${e.type}@${idOf(e.currentTarget)}<${idOf(e.relatedTarget)}`));

  return got;
}

beforeEach(async () => {
  await mount(rowsPage());
});

describe("engine event names", () => {
  test.each([
    ["pointerDown", "c", {x: 0, y: 0}, "mousedown"],
    ["focus", "field", {}, "focusin"],
    ["change", "field", {value: "x", selectionStart: 1, selectionEnd: 1}, "input"],
    ["keyUp", "field", {key: "x", ctrl: true}, "keyup"],
  ])("the engine's %s reaches a page listener for its DOM type", (type, id, fields, domType) => {
    const got: string[] = [];
    $("page").addEventListener(domType, (e) => got.push(`${e.type}@${idOf(e.currentTarget)}`));
    input.send(handleById(id), {type, ...fields});

    expect(got).toEqual([`${domType}@page`]);
  });

  test("a plain focus does not bubble to an ancestor's focus listener", () => {
    const got: string[] = [];
    $("page").addEventListener("focus", (e) => got.push(e.type));
    input.send(handleById("field"), {type: "focus"});

    expect(got).toEqual([]);
  });
});

describe("pointer fields from the wire", () => {
  let event: Record<string, unknown> & {getModifierState(key: string): boolean};

  beforeEach(() => {
    $("c").addEventListener("pointerdown", (e) => {
      event = e as unknown as typeof event;
    });
    input.send(handleById("c"), {type: "pointerDown", x: 12, y: 3, localX: 2, localY: 3, button: 0, pointerId: 7, pointerType: "pen", mods: 2 | 8, t: 42, path: pathFrom("c")});
  });

  test("the modifier flags come from the mods bits", () => {
    expect([event.ctrlKey, event.shiftKey, event.altKey, event.metaKey]).toEqual([true, false, false, true]);
  });

  test("getModifierState reads the mods bits", () => {
    expect(event.getModifierState("Control")).toBe(true);
  });

  test("offsetX, pointerId, pointerType and timeStamp come from the wire", () => {
    expect([event.offsetX, event.pointerId, event.pointerType, event.timeStamp]).toEqual([2, 7, "pen", 42]);
  });

  test("the wire's path and mods fields are not exposed", () => {
    expect(["path" in event, "mods" in event]).toEqual([false, false]);
  });
});

describe("hover events", () => {
  test("pointerOut and pointerOver bubble as out and over events with their relatedTarget", () => {
    const got = listenOnPage(HOVER_TYPES);
    input.send(handleById("a"), {...POINTER_AT, type: "pointerOut", relatedTarget: handleById("b"), path: pathFrom("a")});
    input.send(handleById("b"), {...POINTER_AT, type: "pointerOver", relatedTarget: handleById("a"), path: pathFrom("b")});

    expect(got).toEqual(["pointerout@page<b", "mouseout@page<b", "pointerover@page<a", "mouseover@page<a"]);
  });

  test("enter and leave on a child do not reach the page", () => {
    const got = listenOnPage(HOVER_TYPES);
    input.send(handleById("a"), {...POINTER_AT, type: "pointerLeave", relatedTarget: 0});
    input.send(handleById("b"), {...POINTER_AT, type: "pointerEnter", relatedTarget: 0});

    expect(got).toEqual([]);
  });

  test("enter and leave on the page itself fire with their mouse twins", () => {
    const got = listenOnPage(HOVER_TYPES);
    input.send(handleById("page"), {...POINTER_AT, type: "pointerEnter"});
    input.send(handleById("page"), {...POINTER_AT, type: "pointerLeave", relatedTarget: 0});

    expect(got).toEqual(["pointerenter@page<-", "mouseenter@page<-", "pointerleave@page<-", "mouseleave@page<-"]);
  });

  test("equal pointerLeave JSON on nested nodes reaches each node", () => {
    const got: string[] = [];
    $("a").addEventListener("pointerleave", () => got.push("a"));
    $("scroller").addEventListener("pointerleave", () => got.push("scroller"));
    const leave = {type: "pointerLeave", x: 0, y: 0, localX: -1, localY: -1, tw: 10, th: 10};
    input.send(handleById("a"), leave);
    input.send(handleById("scroller"), leave);

    expect(got).toEqual(["a", "scroller"]);
  });
});
