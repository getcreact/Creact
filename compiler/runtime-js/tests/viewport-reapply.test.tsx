/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {hostGlobals} from "./support/globals.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {render} from "./support/render.js";
import {setStyleGlobals} from "./support/style-globals.js";

installJsonHostPerTest();

beforeEach(() => {
  setStyleGlobals({
    styles: {panel: {color: "#fff"}},
    mq: {
      "(min-width: 900px)": {panel: {height: 10}},
      "(prefers-color-scheme: dark)": {panel: {color: "#000"}},
    },
    viewport: {width: 1000, height: 600},
  });
});

function changeViewport(viewport: Record<string, unknown>): void {
  hostGlobals.__cr_viewport = viewport;
  globalThis.__cr_invalidateViewport?.();
}

function panelProps(): Record<string, unknown> {
  return engine.createdProps(engine.handleFor("box"));
}

function lastPropsSentToPanel(): Record<string, unknown> {
  return engine.lastPropsSentTo(engine.handleFor("box"));
}

describe("viewport changes", () => {
  test("a matching width query applies at mount and vw lengths stay live", async () => {
    const unmount = await render(<box className="panel" style={{width: "50vw"}} />);

    expect(panelProps()).toEqual({color: "#fff", width: "50vw", height: 10});
    unmount();
  });

  test("a mounted node re-resolves a width query without a re-render", async () => {
    const unmount = await render(<box className="panel" style={{width: "50vw"}} />);

    changeViewport({width: 800, height: 600});

    expect(lastPropsSentToPanel()).toEqual({height: null});
    unmount();
  });

  test("a dark color scheme re-resolves a mounted node", async () => {
    const unmount = await render(<box className="panel" />);

    changeViewport({width: 1000, height: 600, colorScheme: "dark"});

    expect(lastPropsSentToPanel()).toEqual({color: "#000"});
    unmount();
  });

  test("switching back to light restores the plain color", async () => {
    const unmount = await render(<box className="panel" />);
    changeViewport({width: 1000, height: 600, colorScheme: "dark"});

    changeViewport({width: 1000, height: 600, colorScheme: "light"});

    expect(lastPropsSentToPanel()).toEqual({color: "#fff"});
    unmount();
  });
});
