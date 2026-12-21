import {afterEach, beforeEach, describe, expect, type Mock, spyOn, test} from "bun:test";
import "../src/reconciler/on-demand/mediaqueries.js";
import "../src/reconciler/on-demand/rootstyles.js";
import {forgetFeatureReports} from "../src/reconciler/features.js";
import {emptyRootContainer} from "../src/reconciler/node.js";
import {setRootRules, trackRootContainer} from "../src/reconciler/root-style.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import installMediaQueries from "../src/reconciler/style/install-media-queries.js";
import {getMatchingMediaTables, setMediaQueries} from "../src/reconciler/style/media-tables.js";
import {parseMediaQuery} from "../src/reconciler/style/media-query.js";
import {platformValues} from "../src/reconciler/style/platform-values.js";
import {installRootStyles} from "../src/reconciler/style/root-rules.js";
import {installSystemValues} from "../src/reconciler/style/system-values.js";
import {setSystemVars, substituteVars} from "../src/reconciler/style/vars.js";
import {noteViewportChanged} from "../src/reconciler/style/viewport.js";
import {hostGlobals} from "./support/globals.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";

installJsonHostPerTest();

let reported: Mock<typeof console.error>;

function reports(): string[] {
  return reported.mock.calls.map((call) => String(call[0]));
}

function loadTables(styles: Record<string, Record<string, unknown>>, mq = {}): void {
  hostGlobals.__cr_styles = styles;
  hostGlobals.__cr_styles_mq = mq;
  invalidateStyleCache();
}

beforeEach(() => {
  reported = spyOn(console, "error").mockImplementation(() => {});
  forgetFeatureReports();
  hostGlobals.__cr_viewport = {width: 800, height: 600};
  noteViewportChanged();
});

afterEach(() => {
  reported.mockRestore();
  installSystemValues();
  installRootStyles();
  installMediaQueries();
  loadTables({});
});

describe("system values without their feature", () => {
  beforeEach(() => {
    setSystemVars(null);
  });

  test("a system colour stays unresolved and is reported once", () => {
    expect(substituteVars("var(--creact-sys-accentcolor)")).toBeNull();
    expect(substituteVars("var(--creact-env-safe-area-inset-top)")).toBeNull();

    expect(reports()).toHaveLength(1);
    expect(reports()[0]).toContain('var(--creact-sys-accentcolor) needs the "systemvalues" feature');
  });

  test("an unknown custom property is not reported", () => {
    expect(substituteVars("var(--creact-own, 4px)")).toBe("4px");
    expect(substituteVars("var(--brand)")).toBeNull();

    expect(reports()).toEqual([]);
  });

  test("resolve once the feature is installed", () => {
    installSystemValues();

    expect(substituteVars("var(--creact-sys-accentcolor)")).toBe("#0078d4");
    expect(reports()).toEqual([]);
  });
});

describe("platform values", () => {
  test("are rebuilt after the viewport is announced as changed", () => {
    const viewport = {width: 800, height: 600, pointer: "fine"};
    hostGlobals.__cr_viewport = viewport;
    const before = platformValues();
    viewport.pointer = "coarse";

    expect(platformValues()).toBe(before);
    noteViewportChanged();
    expect(platformValues().pointer).toBe("coarse");
  });
});

describe("media tables", () => {
  test("share one empty list while the styles have no @media rule", () => {
    loadTables({card: {width: 1}});
    const first = getMatchingMediaTables();
    globalThis.__cr_invalidateViewport?.();

    expect(first).toEqual([]);
    expect(getMatchingMediaTables()).toBe(first);
  });

  describe("with a counting platform reader", () => {
    let reads = 0;

    beforeEach(() => {
      reads = 0;
      setMediaQueries({
        parse: parseMediaQuery,
        platform() {
          reads++;

          return platformValues();
        },
      });
    });

    test("do not read the platform without media queries", () => {
      loadTables({card: {width: 1}});
      getMatchingMediaTables();

      expect(reads).toBe(0);
    });

    test("read the platform once to match a media query", () => {
      loadTables({}, {"(min-width: 600px)": {card: {width: 2}}});

      expect(getMatchingMediaTables()).toEqual([{card: {width: 2}}]);
      expect(reads).toBe(1);
    });
  });
});

describe("root rules without their feature", () => {
  beforeEach(() => {
    setRootRules(null);
  });

  test("a root is sent nothing and plain styles are not reported", () => {
    loadTables({card: {width: 1}});
    trackRootContainer(emptyRootContainer(1));

    expect(engine.calls).toEqual([]);
    expect(reports()).toEqual([]);
  });

  test("a body rule is reported once and not applied", () => {
    loadTables({"&body": {opacity: 0.5}});
    trackRootContainer(emptyRootContainer(1));
    trackRootContainer(emptyRootContainer(2));

    expect(engine.calls).toEqual([]);
    expect(reports()).toHaveLength(1);
    expect(reports()[0]).toContain('a :root or body rule needs the "rootstyles" feature');
  });

  test("a :root rule inside @media is reported too", () => {
    loadTables({}, {"(min-width: 600px)": {"&:root": {opacity: 0.5}}});
    trackRootContainer(emptyRootContainer(1));

    expect(reports()).toHaveLength(1);
  });

  test("apply once the feature is installed", () => {
    installRootStyles();
    loadTables({"&body": {opacity: 0.5}});
    trackRootContainer(emptyRootContainer(1));

    expect(engine.propsSentTo(1)).toEqual([{opacity: 0.5}]);
    expect(reports()).toEqual([]);
  });
});
