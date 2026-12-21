import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act, createElement, type ReactNode} from "react";
import {getDocument} from "../src/web/dom.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {invalidateStyleCache, invalidateVarCache} from "../src/reconciler/style/invalidation.js";
import {WebEngine} from "../src/web/engine/engine.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {createTestRoot} from "./support/render.js";
import type {StubElement} from "./support/stub-element.js";
import {installStubWindow, type StubWindow} from "./support/stub-window.js";
import resetHostState from "../src/testing/host-state.js";
import {registeredNodes} from "../src/reconciler/node-registry.js";

const TABLE = {
  card: {backgroundColor: "var(--bg)", paddingLeft: 1, _rank: 1},
  dark: {"--bg": "#000000"},
  ".dark .card": {paddingLeft: 9, _rank: 2, _target: "card", _when: {up: [{classes: ["dark"]}]}},
};

let win: StubWindow;
let engine: WebEngine;
let root: CrRoot | null = null;

beforeEach(() => {
  win = installStubWindow();
  engine = new WebEngine({document: getDocument(), stage: win.doc.createElement("div"), assetsBase: "/"});
  hostGlobals.__cr_engine = engine;
  hostGlobals.__cr_styles = TABLE;
  hostGlobals.__cr_vars = {bg: "#ffffff"};
  invalidateStyleCache();
  invalidateVarCache();
});

afterEach(() => {
  const mounted = root;
  if (mounted) act(() => mounted.unmount());

  root = null;
  resetHostState();
  clearHostGlobals("__cr_engine", "__cr_styles", "__cr_vars");
  invalidateStyleCache();
  invalidateVarCache();
  win.restore();
});

async function mount(element: ReactNode): Promise<void> {
  const mounted = await createTestRoot();
  root = mounted;
  await act(async () => {
    mounted.render(element);
  });
}

function domStyleOf(id: string): Record<string, string> {
  for (const node of registeredNodes()) {
    if ((node.rawProps as {id?: string}).id !== id) continue;

    const webNode = engine.node(node.hostHandle);
    if (!webNode) throw new Error(`node ${id} has no web element`);

    return (webNode.element as unknown as StubElement).style.props;
  }

  throw new Error(`no node with id ${id}`);
}

describe("the web host gets ancestor-resolved props through the reconciler", () => {
  test("a descendant rule and an inherited variable reach the DOM element", async () => {
    await mount(createElement("box", {className: "dark"}, createElement("box", {id: "card", className: "card"})));

    expect(domStyleOf("card")).toMatchObject({
      "background-color": "#000000",
      "padding-left": "9px",
    });
  });

  test("without the ancestor the plain rule and the global variable apply", async () => {
    await mount(createElement("box", {}, createElement("box", {id: "card", className: "card"})));

    expect(domStyleOf("card")).toMatchObject({
      "background-color": "#ffffff",
      "padding-left": "1px",
    });
  });
});
