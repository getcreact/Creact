/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";

import {hostGlobals} from "./support/globals.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {render} from "./support/render.js";
import {setStyleGlobals} from "./support/style-globals.js";

installJsonHostPerTest();

const DESKTOP = {width: 1000, height: 600};

function loadPanelQueries(panelByQuery: Record<string, Record<string, unknown>>, viewport: Record<string, unknown>): void {
  setStyleGlobals({
    styles: {panel: {color: "#fff"}},
    mq: Object.fromEntries(Object.entries(panelByQuery).map(([query, panel]) => [query, {panel}])),
    viewport,
  });
}

function publish(viewport: Record<string, unknown>): void {
  hostGlobals.__cr_viewport = viewport;
  globalThis.__cr_invalidateViewport?.();
}

function createdPanel(): Record<string, unknown> {
  return engine.createdProps(engine.handleFor("box"));
}

function lastSentToPanel(): Record<string, unknown> {
  return engine.lastPropsSentTo(engine.handleFor("box"));
}

describe("media features evaluated at runtime", () => {
  test("a desktop default matches hover and a fine pointer", async () => {
    loadPanelQueries({"(hover: hover) and (pointer: fine)": {height: 10}}, DESKTOP);
    const unmount = await render(<box className="panel" />);

    expect(createdPanel()).toEqual({color: "#fff", height: 10});
    unmount();
  });

  test("switching to a touch pointer re-resolves mounted nodes", async () => {
    loadPanelQueries({"(hover: hover)": {height: 10}, "(pointer: coarse)": {color: "#000"}}, DESKTOP);
    const unmount = await render(<box className="panel" />);

    publish({width: 390, height: 844, pointer: "coarse"});

    expect(lastSentToPanel()).toEqual({color: "#000", height: null});
    unmount();
  });

  test("switching back to a mouse restores the desktop styles", async () => {
    loadPanelQueries({"(hover: hover)": {height: 10}, "(pointer: coarse)": {color: "#000"}}, DESKTOP);
    const unmount = await render(<box className="panel" />);
    publish({width: 390, height: 844, pointer: "coarse"});

    publish(DESKTOP);

    expect(lastSentToPanel()).toEqual({color: "#fff", height: 10});
    unmount();
  });

  test.each([
    ["hover", "none", {height: 4}],
    ["reducedMotion", true, {color: "#000"}],
  ])("an in-place edit of %s on the viewport is seen after invalidation", async (key, value, expected) => {
    const viewport: Record<string, unknown> = {...DESKTOP};
    loadPanelQueries({"(hover: none)": {height: 4}, "(prefers-reduced-motion: reduce)": {color: "#000"}}, viewport);
    const unmount = await render(<box className="panel" />);

    viewport[key] = value;
    globalThis.__cr_invalidateViewport?.();

    expect(lastSentToPanel()).toEqual(expected);
    unmount();
  });

  test("a landscape viewport skips a portrait query", async () => {
    loadPanelQueries({"(orientation: portrait)": {height: 7}}, DESKTOP);
    const unmount = await render(<box className="panel" />);

    expect(createdPanel()).toEqual({color: "#fff"});
    unmount();
  });

  test("orientation follows a viewport resize", async () => {
    loadPanelQueries({"(orientation: portrait)": {height: 7}}, DESKTOP);
    const unmount = await render(<box className="panel" />);

    publish({width: 600, height: 1000});

    expect(lastSentToPanel()).toEqual({height: 7});
    unmount();
  });
});
