/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {CrMutationObserver} from "../src/dom/observers/mutation-observer.js";
import {CrResizeObserver} from "../src/dom/observers/resize-observer.js";
import {$, installDomElementHarness, layoutRowsPage, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

interface CrFrameGlobals {
  requestAnimationFrame?: unknown;
}

describe("observers without the layout binding", () => {
  const frameGlobals = globalThis as CrFrameGlobals;
  let frames: (() => void)[];
  let originalRequestFrame: unknown;

  function runNextFrame(): void {
    const frame = frames.shift();
    if (!frame) throw new Error("no animation frame was requested");

    frame();
  }

  beforeEach(async () => {
    await mount(rowsPage());
    layoutRowsPage();
    delete (native as unknown as Record<string, unknown>).setLayoutListener;
    frames = [];
    originalRequestFrame = frameGlobals.requestAnimationFrame;
    frameGlobals.requestAnimationFrame = (callback: () => void) => frames.push(callback);
  });

  afterEach(() => {
    frameGlobals.requestAnimationFrame = originalRequestFrame;
  });

  test("fall back to checking once per animation frame", () => {
    const heights: number[] = [];
    new CrResizeObserver((entries) => heights.push(...entries.map((e) => e.contentRect.height))).observe($("a"));
    runNextFrame();
    native.rects.set(handleById("a"), {x: 0, y: 0, w: 200, h: 70});
    runNextFrame();

    expect(heights).toEqual([50, 70]);
  });

  test("stop requesting frames once disconnected", () => {
    const observer = new CrResizeObserver(() => {});
    observer.observe($("a"));
    runNextFrame();
    observer.disconnect();
    frames.shift()?.();

    expect(frames).toHaveLength(0);
  });
});

describe("MutationObserver", () => {
  function warningsWhile(run: () => void): string[] {
    const warnings: string[] = [];
    const consoleWarn = console.warn;
    console.warn = (...args: unknown[]) => void warnings.push(args.join(" "));
    try {
      run();
    } finally {
      console.warn = consoleWarn;
    }

    return warnings;
  }

  test("observing warns that it never reports", () => {
    const warnings = warningsWhile(() => new CrMutationObserver(() => {}).observe({}));

    expect(warnings).toEqual([expect.stringContaining("MutationObserver")]);
  });

  test("takeRecords is always empty", () => {
    const observer = new CrMutationObserver(() => {});
    warningsWhile(() => observer.observe({}));

    expect(observer.takeRecords()).toEqual([]);
  });
});
