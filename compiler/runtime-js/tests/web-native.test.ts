import {afterEach, beforeEach, describe, expect, spyOn, test} from "bun:test";

import {getDocument, getWindow} from "../src/web/dom.js";
import {WebEngine} from "../src/web/engine/engine.js";
import {WebInput} from "../src/web/input/input.js";
import {WebNative} from "../src/web/native.js";
import type {StubElement} from "./support/stub-element.js";
import {installStubWindow, type StubWindow} from "./support/stub-window.js";

let win: StubWindow;

beforeEach(() => {
  win = installStubWindow();
});

afterEach(() => {
  win.restore();
});

function createNative(scale: number, onDispatch?: (json: string) => void) {
  const stage = win.doc.createElement("div");
  const engine = new WebEngine({document: getDocument(), stage, assetsBase: "/"});
  const input = new WebInput({document: getDocument(), window: getWindow(), engine, stage, getScale: () => scale});
  const native = new WebNative({engine, input, getScale: () => scale, onDispatch});

  return {stage, engine, native};
}

function elementOf(engine: WebEngine, handle: number): StubElement {
  const node = engine.node(handle);
  if (!node) throw new Error(`no node for handle ${handle}`);

  return node.element as unknown as StubElement;
}

function ignoreAnswer(): void {}

function scrollableBox() {
  const {engine, native} = createNative(1);
  const box = engine.createPrimitive("box", "{}");
  const el = elementOf(engine, box);
  el.scrollWidth = 900;
  el.clientWidth = 320;
  el.scrollHeight = 500;
  el.clientHeight = 200;

  return {native, box, el};
}

describe("web native shim", () => {
  test("getNodeRect answers in unscaled stage coordinates", () => {
    const {stage, engine, native} = createNative(2);
    const box = engine.createPrimitive("box", "{}");
    stage.rect = {left: 100, top: 50, width: 800, height: 600};
    elementOf(engine, box).rect = {left: 140, top: 70, width: 60, height: 20};

    expect(native.getNodeRect(box)).toEqual({x: 20, y: 10, w: 30, h: 10});
  });

  test("bridge traffic is not echoed to the console", () => {
    const {native} = createNative(1);
    const log = spyOn(console, "log").mockImplementation(() => {});

    try {
      native.dispatch('{"type":"a"}');
      native.query("q", "null", ignoreAnswer, ignoreAnswer);
      expect(log).not.toHaveBeenCalled();
    } finally {
      log.mockRestore();
    }
  });

  test("a dispatch is reported to onDispatch", () => {
    const dispatched: string[] = [];
    const {native} = createNative(1, (json) => dispatched.push(json));

    native.dispatch('{"type":"a"}');

    expect(dispatched).toEqual(['{"type":"a"}']);
  });

  test("a query is not reported as a dispatch", () => {
    const dispatched: string[] = [];
    const {native} = createNative(1, (json) => dispatched.push(json));

    native.query("q", "null", ignoreAnswer, ignoreAnswer);

    expect(dispatched).toEqual([]);
  });
});

describe("web native scrolling", () => {
  test("scrollBy adds to the vertical and horizontal scroll offsets", () => {
    const {native, box, el} = scrollableBox();

    native.scrollBy(box, 10);
    native.scrollBy(box, 5, 40);

    expect([el.scrollTop, el.scrollLeft]).toEqual([15, 40]);
  });

  test("scrollTo with only x leaves the vertical offset alone", () => {
    const {native, box, el} = scrollableBox();
    native.scrollBy(box, 15);

    native.scrollTo(box, undefined, 120);

    expect([el.scrollTop, el.scrollLeft]).toEqual([15, 120]);
  });

  test("scrollTo with only y leaves the horizontal offset alone", () => {
    const {native, box, el} = scrollableBox();
    native.scrollTo(box, undefined, 120);

    native.scrollTo(box, 70);

    expect([el.scrollTop, el.scrollLeft]).toEqual([70, 120]);
  });

  test("the scroll getters read the DOM scroll metrics", () => {
    const {native, box} = scrollableBox();
    native.scrollTo(box, 30, 120);

    expect({
      scrollX: native.getScrollX(box),
      scrollY: native.getScrollY(box),
      contentWidth: native.getContentWidth(box),
      contentHeight: native.getContentHeight(box),
      viewportWidth: native.getViewportWidth(box),
      viewportHeight: native.getViewportHeight(box),
    }).toEqual({scrollX: 120, scrollY: 30, contentWidth: 900, contentHeight: 500, viewportWidth: 320, viewportHeight: 200});
  });
});
