import {afterEach, beforeEach, type Mock, mock, spyOn} from "bun:test";
import {act, createElement, type ReactNode} from "react";

import {forgetFeatureReports} from "../../src/reconciler/features.js";
import type {CrRoot} from "../../src/reconciler/root.js";
import {invalidateStyleCache} from "../../src/reconciler/style/invalidation.js";
import installContextMatcher from "../../src/reconciler/style/install-context-matcher.js";
import {clearHostGlobals, hostGlobals} from "./globals.js";
import {FakeInput} from "./input.js";
import {JsonEngineMock} from "./json-engine.js";
import {mount, rerender} from "./render.js";
import resetHostState from "../../src/testing/host-state.js";

export const PLAIN_TABLE = {
  card: {backgroundColor: "#ffffff", _rank: 1},
  "card:hover": {backgroundColor: "#eeeeee", _rank: 2},
};

export const CONTEXT_TABLE = {
  ...PLAIN_TABLE,
  ".dark .card": {
    backgroundColor: "#000000",
    _rank: 3,
    _target: "card",
    _when: {up: [{classes: ["dark"]}]},
  },
  ".card:focus-visible": {
    opacity: 0.5,
    _rank: 4,
    _target: "card",
    _when: {is: {state: "focus-visible"}},
  },
};

export interface CrContextMatcherPage {
  engine: JsonEngineMock;
  reported: Mock<typeof console.error>;
}

const scanned = globalThis as {__creactScannedFeatures?: Set<string>};

const page: CrContextMatcherPage = {engine: new JsonEngineMock(), reported: mock<typeof console.error>(() => {})};

let root: CrRoot | null = null;

export function installContextMatcherPage(): CrContextMatcherPage {
  beforeEach(() => {
    page.engine = new JsonEngineMock();
    hostGlobals.__cr_engine = page.engine;
    hostGlobals.__cr_input = new FakeInput();
    page.reported = spyOn(console, "error").mockImplementation(() => {});
    forgetFeatureReports();
  });

  afterEach(() => {
    const mounted = root;
    if (mounted) act(() => mounted.unmount());

    root = null;
    page.reported.mockRestore();
    delete scanned.__creactScannedFeatures;
    resetHostState();
    clearHostGlobals("__cr_engine", "__cr_input", "__cr_styles");
    installContextMatcher();
    invalidateStyleCache();
  });

  return page;
}

export function loadTable(table: Record<string, Record<string, unknown>>): void {
  hostGlobals.__cr_styles = table;
  invalidateStyleCache();
}

export function scanNoFeatures(): void {
  scanned.__creactScannedFeatures = new Set();
}

export async function mountTree(element: ReactNode): Promise<void> {
  root = await mount(element);
}

export async function rerenderTree(element: ReactNode): Promise<void> {
  if (!root) throw new Error("no tree is mounted");

  await rerender(root, element);
}

export function darkCard(): ReactNode {
  return createElement("box", {className: "dark"}, createElement("box", {id: "card", className: "card"}));
}
