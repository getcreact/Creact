/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {CrIntersectionObserver} from "../src/dom/observers/intersection-observer.js";
import {notifyLayoutChanged} from "../src/dom/observers/layout-clients.js";
import type {CrIntersectionObserverEntry} from "../src/dom/observers/types.js";
import {$, installDomElementHarness, layoutRowsPage, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

function scrollTo(y: number): void {
  native.scroll.set(handleById("scroller"), {x: 0, y});
  notifyLayoutChanged();
}

function crossings(entries: readonly CrIntersectionObserverEntry[]): [string, boolean, number][] {
  return entries.map((e) => [e.target.id, e.isIntersecting, e.intersectionRatio]);
}

beforeEach(async () => {
  await mount(rowsPage());
  layoutRowsPage();
});

describe("IntersectionObserver thresholds", () => {
  let entries: CrIntersectionObserverEntry[];

  beforeEach(() => {
    entries = [];
    const observer = new CrIntersectionObserver((batch) => entries.push(...batch), {threshold: [0, 0.5, 1]});
    observer.observe($("b"));
    observer.observe($("d"));
    notifyLayoutChanged();
  });

  test("the first layout reports every target's visibility", () => {
    expect(crossings(entries)).toEqual([
      ["b", true, 1],
      ["d", false, 0],
    ]);
  });

  test("scrolling across a threshold reports the new ratios", () => {
    entries.length = 0;
    scrollTo(75);

    expect(crossings(entries)).toEqual([
      ["b", true, 0.5],
      ["d", true, 0.5],
    ]);
  });

  test("a layout that crosses no threshold reports nothing", () => {
    scrollTo(75);
    entries.length = 0;
    scrollTo(75);

    expect(entries).toEqual([]);
  });

  test("scrolling a target fully out and another fully in reports both", () => {
    scrollTo(75);
    entries.length = 0;
    scrollTo(150);

    expect(crossings(entries)).toEqual([
      ["b", false, 0],
      ["d", true, 1],
    ]);
  });
});

describe("IntersectionObserver roots", () => {
  test("an explicit root with rootMargin grows the root bounds", () => {
    const entries: CrIntersectionObserverEntry[] = [];
    const observer = new CrIntersectionObserver((batch) => entries.push(...batch), {root: $("scroller"), rootMargin: "50px 0px"});
    observer.observe($("d"));
    observer.observe($("field"));
    notifyLayoutChanged();

    expect(entries.map((e) => [e.target.id, e.isIntersecting])).toEqual([
      ["d", true],
      ["field", false],
    ]);
    expect(entries[0]?.rootBounds?.toJSON()).toMatchObject({top: -30, height: 200});
  });

  test("rootMargin reads back in its four-value form", () => {
    expect(new CrIntersectionObserver(() => {}, {rootMargin: "50px 0px"}).rootMargin).toBe("50px 0px 50px 0px");
  });

  test("the viewport is the default root", () => {
    native.rects.set(handleById("btn"), {x: 170, y: 400, w: 60, h: 24});
    const entries: CrIntersectionObserverEntry[] = [];
    new CrIntersectionObserver((batch) => entries.push(...batch)).observe($("btn"));
    notifyLayoutChanged();

    expect(entries[0]?.isIntersecting).toBe(false);
    expect(entries[0]?.rootBounds?.toJSON()).toMatchObject({width: 400, height: 300});
  });
});

describe("IntersectionObserver options", () => {
  test("a threshold above 1 throws a RangeError", () => {
    expect(() => new CrIntersectionObserver(() => {}, {threshold: 2})).toThrow(RangeError);
  });

  test("a rootMargin in units other than px or % throws a SyntaxError", () => {
    expect(() => new CrIntersectionObserver(() => {}, {rootMargin: "10em"})).toThrow(SyntaxError);
  });
});
