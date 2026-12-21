/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import type {CrElement} from "../src/dom/element.js";
import {$, input, installDomElementHarness, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

beforeEach(async () => {
  await mount(rowsPage());
});

describe("pointer capture without a native release", () => {
  let moves: string[];

  beforeEach(() => {
    moves = [];
    $("a").addEventListener("pointermove", (e) => moves.push((e.currentTarget as CrElement).id));
    $("a").setPointerCapture(1);
  });

  test("setPointerCapture captures the pointer and asks the engine to", () => {
    expect($("a").hasPointerCapture(1)).toBe(true);
    expect(native.captures).toEqual([["set", handleById("a"), 1]]);
  });

  test("moves over another node are routed to the capturing element", () => {
    input.send(handleById("d"), {type: "pointerMove", x: 5, y: 200});

    expect(moves).toEqual(["a"]);
  });

  test("pointerUp releases the capture without another engine call", () => {
    input.send(handleById("d"), {type: "pointerUp", x: 5, y: 200, button: 0});

    expect($("a").hasPointerCapture(1)).toBe(false);
    expect(native.captures).toEqual([["set", handleById("a"), 1]]);
  });

  test("moves after the release are no longer routed to the capturing element", () => {
    input.send(handleById("d"), {type: "pointerUp", x: 5, y: 200, button: 0});
    input.send(handleById("d"), {type: "pointerMove", x: 5, y: 210});

    expect(moves).toEqual([]);
  });
});

describe("pointer capture with a native capture", () => {
  let lost: string[];

  beforeEach(() => {
    lost = [];
    $("a").addEventListener("lostpointercapture", (e) => lost.push((e.currentTarget as CrElement).id));
    $("a").setPointerCapture(1);
  });

  test("releasePointerCapture goes to the engine", () => {
    $("a").releasePointerCapture(1);

    expect(native.captures.at(-1)).toEqual(["release", handleById("a"), 1]);
  });

  test("releasePointerCapture drops the capture without a local lostpointercapture", () => {
    $("a").releasePointerCapture(1);

    expect($("a").hasPointerCapture(1)).toBe(false);
    expect(lost).toEqual([]);
  });

  test("lostpointercapture from the engine reaches the element and drops the capture", () => {
    input.send(handleById("a"), {type: "lostPointerCapture", x: 5, y: 20, pointerId: 1});

    expect(lost).toEqual(["a"]);
    expect($("a").hasPointerCapture(1)).toBe(false);
  });
});

test("a capture the engine refuses is not held", () => {
  native.setPointerCapture = (...args: unknown[]): boolean => {
    native.captures.push(["set", ...args]);

    return false;
  };
  $("a").setPointerCapture(1);

  expect($("a").hasPointerCapture(1)).toBe(false);
});
