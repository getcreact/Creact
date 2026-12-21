import {afterEach, beforeEach} from "bun:test";
import {act, createElement, type ReactNode} from "react";

import type {CrRoot} from "../../src/reconciler/root.js";
import {invalidateStyleCache} from "../../src/reconciler/style/invalidation.js";
import {clearHostGlobals, hostGlobals} from "./globals.js";
import {FakeInput} from "./input.js";
import {JsonEngineMock} from "./json-engine.js";
import {createTestRoot} from "./render.js";
import resetHostState from "../../src/testing/host-state.js";

export interface CrStyleTablePage {
  engine: JsonEngineMock;
  input: FakeInput;
}

const page: CrStyleTablePage = {engine: new JsonEngineMock(), input: new FakeInput()};

let root: CrRoot | null = null;

export function installStyleTablePage(table: Record<string, unknown>): CrStyleTablePage {
  beforeEach(() => {
    page.engine = new JsonEngineMock();
    page.input = new FakeInput();
    hostGlobals.__cr_engine = page.engine;
    hostGlobals.__cr_input = page.input;
    hostGlobals.__cr_styles = table;
    invalidateStyleCache();
  });

  afterEach(() => {
    const mounted = root;
    if (mounted) act(() => mounted.unmount());

    root = null;
    resetHostState();
    clearHostGlobals("__cr_engine", "__cr_input", "__cr_styles");
    invalidateStyleCache();
  });

  return page;
}

export function reloadStyleTable(table: Record<string, unknown>): void {
  hostGlobals.__cr_styles = table;
  act(() => globalThis.__cr_onTablesChanged?.());
}

export async function renderTree(element: ReactNode): Promise<void> {
  const mounted = root ?? (await createTestRoot());
  root = mounted;
  await act(async () => {
    mounted.render(element);
  });
}

export function callCount(): number {
  return page.engine.calls.length;
}

export function propsSentSince(handle: number, from: number): Record<string, unknown>[] {
  return page.engine.calls
    .slice(from)
    .filter((call) => call.op === "setProps" && call.args[0] === handle)
    .map((call) => JSON.parse(call.args[1] as string) as Record<string, unknown>);
}

export function box(props: Record<string, unknown>, ...children: ReactNode[]): ReactNode {
  return createElement("box", props, ...children);
}

export function currentProps(handle: number): Record<string, unknown> {
  const props = {...page.engine.createdProps(handle)};
  for (const diff of page.engine.propsSentTo(handle)) {
    for (const [key, value] of Object.entries(diff)) {
      if (value === null) delete props[key];
      else props[key] = value;
    }
  }

  return props;
}
