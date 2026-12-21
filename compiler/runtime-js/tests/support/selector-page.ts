import {afterEach, beforeEach} from "bun:test";
import path from "node:path";
import {act, createElement, type ReactNode} from "react";

import type {CrRoot} from "../../src/reconciler/root.js";
import {invalidateStyleCache, invalidateVarCache} from "../../src/reconciler/style/invalidation.js";
import {clearHostGlobals, hostGlobals} from "./globals.js";
import {FakeInput} from "./input.js";
import {JsonEngineMock} from "./json-engine.js";
import {mount, rerender} from "./render.js";
import {handleById} from "./registered-nodes.js";
import resetHostState from "../../src/testing/host-state.js";

interface CrCompiledCss {
  styles: unknown;
  mq: unknown;
  vars: unknown;
}

const EXTRACT_MODULE = path.resolve(import.meta.dir, "../../../vite-plugin-creact/tests/support/extract.ts");

const {extract} = (await import(EXTRACT_MODULE)) as {extract: (css: string) => CrCompiledCss};

const TEXT_TAGS = new Set(["h1", "h2", "span", "p", "strong", "em", "code"]);

const INPUT_TAGS = new Set(["input", "textarea"]);

let engine = new JsonEngineMock();
let input = new FakeInput();
let root: CrRoot | null = null;

export function installSelectorPage(): void {
  beforeEach(() => {
    engine = new JsonEngineMock();
    input = new FakeInput();
    hostGlobals.__cr_engine = engine;
    hostGlobals.__cr_input = input;
    hostGlobals.__cr_viewport = {width: 1280, height: 720};
  });

  afterEach(() => {
    const mounted = root;
    if (mounted) act(() => mounted.unmount());

    root = null;
    resetHostState();
    clearHostGlobals("__cr_engine", "__cr_input", "__cr_styles", "__cr_styles_mq", "__cr_vars", "__cr_viewport");
    invalidateStyleCache();
    invalidateVarCache();
  });
}

export function loadCss(css: string): void {
  const {styles, mq, vars} = extract(css);
  hostGlobals.__cr_styles = styles;
  hostGlobals.__cr_styles_mq = mq;
  hostGlobals.__cr_vars = vars;
  invalidateStyleCache();
  invalidateVarCache();
}

export async function mountPage(element: ReactNode): Promise<void> {
  root = await mount(element);
}

export async function rerenderPage(element: ReactNode): Promise<void> {
  if (!root) throw new Error("no page is mounted");

  await rerender(root, element);
}

export function setViewport(viewport: Record<string, unknown>): void {
  act(() => {
    hostGlobals.__cr_viewport = viewport;
    globalThis.__cr_invalidateViewport?.();
  });
}

function propsSentTo(handle: number): Record<string, unknown> {
  const merged: Record<string, unknown> = {};
  for (const call of engine.calls) {
    const json = call.op === "createPrimitive" && call.args[2] === handle ? call.args[1] : call.op === "setProps" && call.args[0] === handle ? call.args[1] : null;
    if (json === null) continue;

    for (const [key, value] of Object.entries(JSON.parse(json as string))) {
      if (value === null) delete merged[key];
      else merged[key] = value;
    }
  }

  return merged;
}

export function styleOf(id: string): Record<string, unknown> {
  return propsSentTo(handleById(id));
}

export function rootProps(): Record<string, unknown> {
  const [setRoot] = engine.callsOf("setRoot");
  if (!setRoot) throw new Error("no root was set");

  return propsSentTo(setRoot.args[0] as number);
}

export function send(id: string, event: Record<string, unknown>): void {
  act(() => {
    input.send(handleById(id), event);
  });
}

function primitiveFor(tag: string): string {
  if (TEXT_TAGS.has(tag)) return "text";
  if (INPUT_TAGS.has(tag)) return "textinput";

  return "box";
}

export function el(tag: string, props: Record<string, unknown>, ...children: ReactNode[]): ReactNode {
  return createElement(primitiveFor(tag), {__crTag: tag, ...props}, ...children);
}
