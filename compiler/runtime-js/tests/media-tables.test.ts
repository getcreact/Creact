import {afterEach, beforeEach, describe, expect, spyOn, test} from "bun:test";
import "../src/reconciler/on-demand/mediaqueries.js";
import {forgetFeatureReports} from "../src/reconciler/features.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {parseMediaQuery} from "../src/reconciler/style/media-query.js";
import {getMatchingMediaTables, setMediaQueries} from "../src/reconciler/style/media-tables.js";
import {platformValues} from "../src/reconciler/style/platform-values.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {installStyleGlobalsPerTest, setStyleGlobals} from "./support/style-globals.js";

const MEDIA_QUERIES = {parse: parseMediaQuery, platform: platformValues};

const WIDE = {card: {width: 2}};

installStyleGlobalsPerTest({styles: {}, mq: {"(min-width: 600px)": WIDE}, viewport: {width: 800, height: 600}});

function replaceViewport(viewport: Record<string, unknown>): void {
  hostGlobals.__cr_viewport = viewport;
  globalThis.__cr_invalidateViewport?.();
}

describe("getMatchingMediaTables", () => {
  test("returns the same array while the viewport object is unchanged", () => {
    const first = getMatchingMediaTables();
    expect(first).toEqual([WIDE]);
    expect(getMatchingMediaTables()).toBe(first);
  });

  test("recomputes after the host replaces the viewport", () => {
    const first = getMatchingMediaTables();
    replaceViewport({width: 400, height: 600});
    const second = getMatchingMediaTables();
    expect(second).not.toBe(first);
    expect(second).toEqual([]);
  });

  test("follows an in-place width change of the same viewport object", () => {
    const vp = {width: 800, height: 600};
    hostGlobals.__cr_viewport = vp;
    expect(getMatchingMediaTables()).toEqual([WIDE]);
    vp.width = 400;
    expect(getMatchingMediaTables()).toEqual([]);
  });

  describe("platform-only queries", () => {
    const calm = {card: {opacity: 1}};
    const touch = {card: {padding: 8}};

    beforeEach(() => {
      setStyleGlobals({mq: {"(prefers-reduced-motion: reduce)": calm, "(pointer: coarse)": touch}});
    });

    test("match nothing on a plain desktop viewport", () => {
      expect(getMatchingMediaTables()).toEqual([]);
    });

    test("follow a reduced motion change", () => {
      getMatchingMediaTables();
      replaceViewport({width: 800, height: 600, reducedMotion: true});

      expect(getMatchingMediaTables()).toEqual([calm]);
    });

    test("follow a pointer change", () => {
      getMatchingMediaTables();
      replaceViewport({width: 800, height: 600, pointer: "coarse"});

      expect(getMatchingMediaTables()).toEqual([touch]);
    });
  });

  test("keeps one array while the host has set no viewport", () => {
    clearHostGlobals("__cr_viewport");
    expect(getMatchingMediaTables()).toBe(getMatchingMediaTables());
  });
});

describe("media tables without the media query parser", () => {
  afterEach(() => {
    setMediaQueries(MEDIA_QUERIES);
  });

  test("apply nothing and say once that media queries were left out", () => {
    const warn = spyOn(console, "error").mockImplementation(() => {});
    try {
      forgetFeatureReports();
      setMediaQueries(null);
      expect(getMatchingMediaTables()).toEqual([]);
      invalidateStyleCache();
      expect(getMatchingMediaTables()).toEqual([]);

      expect(warn).toHaveBeenCalledTimes(1);
      expect(String(warn.mock.calls[0]?.[0])).toContain("@media");
      expect(String(warn.mock.calls[0]?.[0])).toContain('needs the "mediaqueries" feature');
    } finally {
      warn.mockRestore();
    }
  });

  test("stay quiet when the style tables have no @media rules", () => {
    const warn = spyOn(console, "error").mockImplementation(() => {});
    try {
      hostGlobals.__cr_styles_mq = {};
      setMediaQueries(null);
      expect(getMatchingMediaTables()).toEqual([]);
      expect(warn).not.toHaveBeenCalled();
    } finally {
      warn.mockRestore();
    }
  });

  test("apply again once the parser is installed", () => {
    setMediaQueries(null);
    setMediaQueries(MEDIA_QUERIES);

    expect(getMatchingMediaTables()).toEqual([WIDE]);
  });
});
