/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import type {CrNodeLayoutBox} from "../src/native-api/types.js";
import {$, installDomElementHarness, layoutRowsPage, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

function layoutBox(fields: Partial<CrNodeLayoutBox>): CrNodeLayoutBox {
  return {x: 0, y: 0, w: 0, h: 0, bt: 0, br: 0, bb: 0, bl: 0, pt: 0, pr: 0, pb: 0, pl: 0, ...fields};
}

beforeEach(async () => {
  await mount(rowsPage());
});

describe("geometry from native layout", () => {
  beforeEach(() => {
    layoutRowsPage();
  });

  test("getBoundingClientRect is in viewport coordinates", () => {
    expect($("c").getBoundingClientRect().toJSON()).toEqual({x: 10, y: 120, width: 200, height: 50, top: 120, right: 210, bottom: 170, left: 10});
  });

  test("getBoundingClientRect applies ancestor scroll", () => {
    native.scroll.set(handleById("scroller"), {x: 0, y: 40});

    expect($("c").getBoundingClientRect().top).toBe(80);
  });

  test("getClientRects holds the one layout box", () => {
    expect($("c").getClientRects()).toHaveLength(1);
  });

  test("offsetWidth and offsetHeight are the layout size", () => {
    expect([$("c").offsetWidth, $("c").offsetHeight]).toEqual([200, 50]);
  });

  test("offsetParent and offsets are relative to the scroll container, ignoring its scroll", () => {
    native.scroll.set(handleById("scroller"), {x: 0, y: 40});

    expect($("c").offsetParent).toBe($("scroller"));
    expect([$("c").offsetLeft, $("c").offsetTop]).toEqual([0, 100]);
  });

  test("clientHeight, scrollHeight and scrollWidth follow the scroll container's layout", () => {
    expect([$("scroller").clientHeight, $("scroller").scrollHeight, $("scroller").scrollWidth]).toEqual([100, 250, 200]);
  });

  test("scrollTop reads the native scroll position", () => {
    native.scroll.set(handleById("scroller"), {x: 0, y: 40});

    expect($("scroller").scrollTop).toBe(40);
  });
});

describe("geometry with a layout box from the engine", () => {
  beforeEach(() => {
    layoutRowsPage();
    const boxes = new Map<number, CrNodeLayoutBox>([
      [handleById("scroller"), layoutBox({x: 10, y: 20, w: 200, h: 100, bt: 2, br: 3, bb: 2, bl: 3})],
      [handleById("c"), layoutBox({x: 13, y: 122, w: 200, h: 50})],
    ]);
    native.getNodeLayoutBox = (handle) => boxes.get(handle) ?? null;
    native.rects.set(handleById("c"), {x: -87, y: 97, w: 400, h: 100});
    native.scroll.set(handleById("scroller"), {x: 0, y: 40});
  });

  test("getBoundingClientRect keeps the transformed rect", () => {
    expect($("c").getBoundingClientRect().width).toBe(400);
  });

  test("offset sizes and positions read the untransformed layout box", () => {
    expect([$("c").offsetWidth, $("c").offsetHeight, $("c").offsetLeft, $("c").offsetTop]).toEqual([200, 50, 0, 100]);
  });

  test("client sizes exclude the borders", () => {
    expect([$("scroller").clientWidth, $("scroller").clientHeight]).toEqual([194, 96]);
  });

  test("clientLeft and clientTop are the border widths", () => {
    expect([$("scroller").clientLeft, $("scroller").clientTop]).toEqual([3, 2]);
  });
});

describe("an element with no layout yet", () => {
  test("measures zero", () => {
    expect($("a").getBoundingClientRect().width).toBe(0);
  });

  test("has no client rects", () => {
    expect($("a").getClientRects()).toEqual([]);
  });
});
