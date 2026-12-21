import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {CrMediaQueryList, CrMediaQueryListEvent, crMatchMedia, installMatchMedia, watchedMediaQueryLists} from "../src/globals/match-media.js";
import {installFakePlatform, setFakeViewport, uninstallFakePlatform} from "./support/fake-platform.js";

const NARROW = "(max-width: 800px)";

function recordChanges(mql: CrMediaQueryList): [string, boolean][] {
  const changes: [string, boolean][] = [];
  mql.addEventListener("change", (event) => {
    if (!(event instanceof CrMediaQueryListEvent)) throw new TypeError("change is not a MediaQueryListEvent");
    changes.push([event.media, event.matches]);
  });

  return changes;
}

function noop(): void {}

beforeEach(() => {
  installFakePlatform({viewport: {width: 1024, height: 768}});
});

afterEach(() => {
  uninstallFakePlatform();
});

describe("matchMedia", () => {
  test("returns a MediaQueryList for the query", () => {
    const mql = crMatchMedia(NARROW);

    expect(mql).toBeInstanceOf(CrMediaQueryList);
    expect(mql.media).toBe(NARROW);
    expect(Object.prototype.toString.call(mql)).toBe("[object MediaQueryList]");
  });

  test("matches follows the live viewport", () => {
    const mql = crMatchMedia(NARROW);
    expect(mql.matches).toBe(false);

    setFakeViewport({width: 700, height: 500});

    expect(mql.matches).toBe(true);
  });

  test("MediaQueryList cannot be constructed directly", () => {
    expect(() => new CrMediaQueryList()).toThrow(TypeError);
  });
});

describe("MediaQueryList change events", () => {
  test("fire a MediaQueryListEvent only when the result flips", () => {
    const changes = recordChanges(crMatchMedia(NARROW));

    setFakeViewport({width: 1000, height: 500});
    setFakeViewport({width: 700, height: 500});
    setFakeViewport({width: 600, height: 500});
    setFakeViewport({width: 900, height: 500});

    expect(changes).toEqual([
      [NARROW, true],
      [NARROW, false],
    ]);
  });

  test("onchange and addListener fire until removed", () => {
    const mql = crMatchMedia("(orientation: portrait)");
    const calls: string[] = [];
    const legacy = (event: unknown): void => {
      calls.push(`legacy ${event instanceof CrMediaQueryListEvent && event.matches}`);
    };
    mql.onchange = (event) => calls.push(`onchange ${event.matches}`);
    mql.addListener(legacy);

    setFakeViewport({width: 400, height: 800});
    mql.removeListener(legacy);
    mql.onchange = null;
    setFakeViewport({width: 800, height: 400});

    expect(calls).toEqual(["onchange true", "legacy true"]);
  });

  test("a listener added later compares against the value at that time", () => {
    const mql = crMatchMedia(NARROW);
    setFakeViewport({width: 700, height: 500});
    const changes = recordChanges(mql);

    setFakeViewport({width: 600, height: 500});
    setFakeViewport({width: 900, height: 500});

    expect(changes).toEqual([[NARROW, false]]);
  });
});

describe("MediaQueryList viewport subscription", () => {
  test("a list without listeners is not watched", () => {
    const before = watchedMediaQueryLists();

    crMatchMedia("(min-width: 1px)");

    expect(watchedMediaQueryLists()).toBe(before);
  });

  test("the same listener added twice is watched once until removed", () => {
    const before = watchedMediaQueryLists();
    const mql = crMatchMedia("(min-width: 1px)");

    mql.addEventListener("change", noop);
    mql.addEventListener("change", noop);
    expect(watchedMediaQueryLists()).toBe(before + 1);

    mql.removeEventListener("change", noop);
    expect(watchedMediaQueryLists()).toBe(before);
  });

  test("a once listener stops the watch after it fires", () => {
    const before = watchedMediaQueryLists();
    const mql = crMatchMedia("(min-width: 1px)");

    mql.addEventListener("change", noop, {once: true});
    expect(watchedMediaQueryLists()).toBe(before + 1);

    setFakeViewport({width: 0, height: 0});
    expect(watchedMediaQueryLists()).toBe(before);
  });

  test("aborting a listener's signal stops the watch", () => {
    const before = watchedMediaQueryLists();
    const mql = crMatchMedia("(min-width: 1px)");
    const controller = new AbortController();

    mql.addEventListener("change", noop, {signal: controller.signal as never});
    expect(watchedMediaQueryLists()).toBe(before + 1);

    controller.abort();
    expect(watchedMediaQueryLists()).toBe(before);
  });

  test("onchange is watched while set", () => {
    const before = watchedMediaQueryLists();
    const mql = crMatchMedia("(min-width: 1px)");

    mql.onchange = noop;
    expect(watchedMediaQueryLists()).toBe(before + 1);

    mql.onchange = null;
    expect(watchedMediaQueryLists()).toBe(before);
  });
});

describe("installMatchMedia", () => {
  test("installs matchMedia and its classes on a bare global", () => {
    const g: Record<string, unknown> = {};

    installMatchMedia(g);

    expect(g.matchMedia).toBe(crMatchMedia);
    expect(g.MediaQueryList).toBe(CrMediaQueryList);
    expect(g.MediaQueryListEvent).toBe(CrMediaQueryListEvent);
  });

  test("keeps a matchMedia the global already has", () => {
    const existing = (): null => null;
    const g: Record<string, unknown> = {matchMedia: existing};

    installMatchMedia(g);

    expect(g.matchMedia).toBe(existing);
  });
});
