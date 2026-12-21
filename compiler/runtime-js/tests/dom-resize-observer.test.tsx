/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {notifyLayoutChanged} from "../src/dom/observers/layout-clients.js";
import {CrResizeObserver} from "../src/dom/observers/resize-observer.js";
import type {CrResizeObserverEntry} from "../src/dom/observers/types.js";
import {$, el, installDomElementHarness, layoutRowsPage, mount, native, rerender, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

function observeScrollerAndRowA(batches: CrResizeObserverEntry[][]): CrResizeObserver {
  const observer = new CrResizeObserver((entries) => batches.push(entries));
  observer.observe($("scroller"));
  observer.observe($("a"));

  return observer;
}

function resizedIds(batch: readonly CrResizeObserverEntry[] | undefined): string[] {
  return (batch ?? []).map((entry) => entry.target.id);
}

describe("ResizeObserver", () => {
  beforeEach(async () => {
    await mount(rowsPage());
    layoutRowsPage();
  });

  test("observing installs the layout listener and asks the host for notifications", () => {
    observeScrollerAndRowA([]);

    expect(native.layoutListener).toBe(notifyLayoutChanged);
    expect(native.notifyRequests).toBeGreaterThan(0);
  });

  test("the first layout reports every observed element with its sizes", () => {
    const batches: CrResizeObserverEntry[][] = [];
    observeScrollerAndRowA(batches);
    notifyLayoutChanged();

    expect(batches).toHaveLength(1);
    expect(batches[0]?.map((e) => [e.target.id, e.contentRect.width, e.borderBoxSize[0]?.blockSize])).toEqual([
      ["scroller", 200, 100],
      ["a", 200, 50],
    ]);
  });

  test("a layout with no size change reports nothing", () => {
    const batches: CrResizeObserverEntry[][] = [];
    observeScrollerAndRowA(batches);
    notifyLayoutChanged();
    notifyLayoutChanged();

    expect(batches).toHaveLength(1);
  });

  test("only the element whose size changed is reported, scrolling alone is not", () => {
    const batches: CrResizeObserverEntry[][] = [];
    observeScrollerAndRowA(batches);
    notifyLayoutChanged();
    native.rects.set(handleById("a"), {x: 10, y: 20, w: 200, h: 80});
    native.scroll.set(handleById("scroller"), {x: 0, y: 30});
    notifyLayoutChanged();

    expect(resizedIds(batches[1])).toEqual(["a"]);
  });

  test("an unobserved element is no longer reported", () => {
    const batches: CrResizeObserverEntry[][] = [];
    const observer = observeScrollerAndRowA(batches);
    notifyLayoutChanged();
    observer.unobserve($("a"));
    native.rects.set(handleById("a"), {x: 10, y: 20, w: 200, h: 10});
    notifyLayoutChanged();

    expect(batches).toHaveLength(1);
  });

  test("disconnecting the last observer removes the layout listener", () => {
    observeScrollerAndRowA([]).disconnect();

    expect(native.layoutListener).toBeNull();
  });

  test("observe() rejects things that are not elements", () => {
    expect(() => new CrResizeObserver(() => {}).observe(5)).toThrow(TypeError);
  });

  test("a throwing callback is reported and the others still run", () => {
    let ran = false;
    const errors: unknown[] = [];
    const consoleError = console.error;
    console.error = (...args: unknown[]) => void errors.push(args);
    try {
      new CrResizeObserver(() => {
        throw new Error("boom");
      }).observe($("a"));
      new CrResizeObserver(() => {
        ran = true;
      }).observe($("b"));
      notifyLayoutChanged();
    } finally {
      console.error = consoleError;
    }

    expect(ran).toBe(true);
    expect(errors).toHaveLength(1);
  });
});

describe("ResizeObserver box sizes", () => {
  const layout = {x: 10, y: 20, w: 200, h: 50, bt: 1, br: 1, bb: 1, bl: 1, pt: 4, pr: 8, pb: 4, pl: 8};
  let content: CrResizeObserverEntry[];
  let border: CrResizeObserverEntry[];

  beforeEach(async () => {
    await mount(rowsPage());
    layoutRowsPage();
    layout.pl = 8;
    native.getNodeLayoutBox = (handle) => (handle === handleById("a") ? layout : null);
    content = [];
    border = [];
    new CrResizeObserver((entries) => content.push(...entries)).observe($("a"));
    new CrResizeObserver((entries) => border.push(...entries)).observe($("a"), {box: "border-box"});
    notifyLayoutChanged();
  });

  test("contentRect is the untransformed content box", () => {
    expect(content[0]?.contentRect.toJSON()).toMatchObject({x: 8, y: 4, width: 182, height: 40});
  });

  test("contentBoxSize and borderBoxSize are the content and border box sizes", () => {
    expect(content[0]?.contentBoxSize[0]).toEqual({inlineSize: 182, blockSize: 40});
    expect(content[0]?.borderBoxSize[0]).toEqual({inlineSize: 200, blockSize: 50});
  });

  test("a changed rect with an unchanged layout box reports to neither observer", () => {
    native.rects.set(handleById("a"), {x: 0, y: 0, w: 400, h: 100});
    notifyLayoutChanged();

    expect([content.length, border.length]).toEqual([1, 1]);
  });

  test("a padding change reports to the content-box observer only", () => {
    layout.pl = 18;
    notifyLayoutChanged();

    expect([content.length, border.length]).toEqual([2, 1]);
    expect(content[1]?.contentRect.width).toBe(172);
  });
});

describe("ResizeObserver and unmounting", () => {
  test("unmounting an observed node stops the observer listening for layout", async () => {
    const page = (withChild: boolean) => el("div", {id: "page"}, withChild ? el("div", {id: "x"}) : null);
    await mount(page(true));
    new CrResizeObserver(() => {}).observe($("x"));
    expect(native.layoutListener).not.toBeNull();

    await rerender(page(false));

    expect(native.layoutListener).toBeNull();
  });
});
