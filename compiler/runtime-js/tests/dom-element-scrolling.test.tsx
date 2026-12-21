/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import type {CrElement} from "../src/dom/element.js";
import {$, installDomElementHarness, layoutRowsPage, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

let scroller: CrElement;

beforeEach(async () => {
  await mount(rowsPage());
  layoutRowsPage();
  scroller = $("scroller");
});

describe("scrollTop and scrollLeft", () => {
  test.each([
    [70, 70],
    [1000, 150],
    [-5, 0],
  ])("setting scrollTop to %p reads back %p", (target, expected) => {
    scroller.scrollTop = target;

    expect(scroller.scrollTop).toBe(expected);
  });

  test("scrollLeft stays 0 without horizontal overflow", () => {
    scroller.scrollLeft = 20;

    expect(scroller.scrollLeft).toBe(0);
  });

  test("a target past the known content goes to the host unclamped, a negative one as 0", () => {
    native.scrollCalls = [];
    scroller.scrollTop = 1000;
    scroller.scrollTop = -5;

    expect(native.scrollCalls.map((c) => c.y)).toEqual([1000, 0]);
  });
});

describe("scrollTo and scrollBy", () => {
  test("scrollTo takes x and y numbers", () => {
    scroller.scrollTo(0, 60);

    expect(scroller.scrollTop).toBe(60);
  });

  test("scrollBy takes an options object", () => {
    scroller.scrollTo(0, 60);
    scroller.scrollBy({top: 30});

    expect(scroller.scrollTop).toBe(90);
  });

  test("scrollBy takes numbers and clamps at the top", () => {
    scroller.scrollTo(0, 60);
    scroller.scrollBy(0, -100);

    expect(scroller.scrollTop).toBe(0);
  });

  test("scrollTo with smooth behavior lands on the target without a smooth engine", () => {
    scroller.scrollTo({top: 50, behavior: "smooth"});

    expect(scroller.scrollTop).toBe(50);
  });

  test("smooth scrolling uses the engine's smoothScrollTo when it has one", () => {
    (native as unknown as {smoothScrollTo: (...args: unknown[]) => void}).smoothScrollTo = (...args) => native.smooth.push(args);
    scroller.scrollTo({top: 50, behavior: "smooth"});

    expect(native.smooth).toEqual([[handleById("scroller"), 50, undefined]]);
  });
});

describe("scrollIntoView", () => {
  test.each([
    ["d", undefined, 0, 150],
    ["b", {block: "end"}, 0, 0],
    ["c", {block: "center"}, 0, 75],
    ["c", {block: "nearest"}, 75, 75],
    ["e", {block: "nearest"}, 75, 150],
    ["a", {block: "nearest"}, 150, 0],
    ["e", false, 0, 150],
  ] as const)("#%s with %p from scrollTop %p scrolls to %p", (id, options, from, expected) => {
    scroller.scrollTop = from;
    $(id).scrollIntoView(options);

    expect(scroller.scrollTop).toBe(expected);
  });
});
