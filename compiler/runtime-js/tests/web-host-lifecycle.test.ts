import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {resolveStyle} from "../src/reconciler/style/element-style.js";
import createWebHost from "../src/web/host/host.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {installStubWindow, type StubWindow} from "./support/stub-window.js";

const WEB_HOST_GLOBALS = ["__cr_engine", "__cr_input", "__cr_native", "__cr_host"] as const;

let win: StubWindow;

beforeEach(() => {
  win = installStubWindow();
});

afterEach(() => {
  win.restore();
  clearHostGlobals(...WEB_HOST_GLOBALS);
});

function createHost(styles: Record<string, Record<string, unknown>> = {}) {
  return createWebHost({
    width: 320,
    height: 200,
    styles,
    stylesUrl: null,
    varsUrl: null,
    mqUrl: null,
    keyframesUrl: null,
  });
}

describe("web host dispose", () => {
  test("removes everything the host added to the page", async () => {
    const doc = win.doc;
    doc.body.className = "app";

    const host = await createHost();
    expect(doc.body.children.length).toBeGreaterThan(0);

    host.dispose();

    expect(doc.body.children).toEqual([]);
    expect(doc.head.children).toEqual([]);
    expect(doc.body.className).toBe("app");
    expect(doc.body.hasAttribute("data-cr-debug-panel")).toBe(false);
    expect(doc.documentElement.hasAttribute("data-cr-debug-panel")).toBe(false);
  });

  test("releases the host globals", async () => {
    const host = await createHost();
    expect(WEB_HOST_GLOBALS.filter((key) => hostGlobals[key] === undefined)).toEqual([]);

    host.dispose();

    expect(WEB_HOST_GLOBALS.filter((key) => hostGlobals[key] !== undefined)).toEqual([]);
  });

  test("a second host after dispose leaves one debug panel", async () => {
    (await createHost()).dispose();
    await createHost();

    const controls = win.doc.body.children.filter((child) => child.className.includes("cr-controls"));
    expect(controls).toHaveLength(1);
  });

  test("a host created after dispose resolves its own style tables", async () => {
    (await createHost({a: {width: 1}})).dispose();
    expect(resolveStyle("a").width).toBe(1);

    await createHost({a: {width: 2}});

    expect(resolveStyle("a").width).toBe(2);
  });

  test("the toggle key stops reaching the page after dispose", async () => {
    const host = await createHost();
    host.dispose();

    expect(win.listeners.get("keydown") ?? []).toEqual([]);
    expect(win.listeners.get("keyup") ?? []).toEqual([]);
    expect(win.listeners.get("resize") ?? []).toEqual([]);
  });
});

describe("web host color scheme", () => {
  test("publishes the page's preferred color scheme", async () => {
    win.setDarkScheme(true);
    await createHost();

    expect(globalThis.__cr_viewport?.colorScheme).toBe("dark");
  });

  test("follows prefers-color-scheme changes and invalidates the viewport once", async () => {
    await createHost();
    expect(globalThis.__cr_viewport?.colorScheme).toBe("light");
    const invalidate = globalThis.__cr_invalidateViewport;
    let invalidations = 0;
    globalThis.__cr_invalidateViewport = () => invalidations++;
    try {
      win.setDarkScheme(true);
    } finally {
      globalThis.__cr_invalidateViewport = invalidate;
    }

    expect(globalThis.__cr_viewport).toEqual({width: 320, height: 200, colorScheme: "dark"});
    expect(invalidations).toBe(1);
  });

  test("stops following prefers-color-scheme once disposed", async () => {
    const host = await createHost();
    expect(win.colorSchemeListeners).not.toEqual([]);

    host.dispose();

    expect(win.colorSchemeListeners).toEqual([]);
  });
});
