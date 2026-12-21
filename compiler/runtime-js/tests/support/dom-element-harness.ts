import {afterEach, beforeEach} from "bun:test";
import {act, createElement, type ReactNode} from "react";

import {type CrElement, elementForHandle} from "../../src/dom/element.js";
import {resetRoutedEvents} from "../../src/dom/routed-events.js";
import {resetObservers} from "../../src/dom/observers/layout-clients.js";
import type {CrRoot} from "../../src/reconciler/root.js";
import {invalidateStyleCache} from "../../src/reconciler/style/invalidation.js";
import {FakeNative} from "./fake-native.js";
import {clearHostGlobals, hostGlobals} from "./globals.js";
import {JsonEngineMock} from "./json-engine.js";
import {MultiInput} from "./multi-input.js";
import {handleById} from "./registered-nodes.js";
import {mount as mountRoot, rerender as rerenderRoot} from "./render.js";
import resetHostState from "../../src/testing/host-state.js";

export let input: MultiInput;

export let native: FakeNative;

let root: CrRoot | null = null;

export function installDomElementHarness(): void {
  beforeEach(() => {
    input = new MultiInput();
    native = new FakeNative();
    hostGlobals.__cr_engine = new JsonEngineMock();
    hostGlobals.__cr_input = input;
    hostGlobals.__cr_native = native;
    hostGlobals.__cr_styles = {};
    hostGlobals.__cr_viewport = {width: 400, height: 300};
  });

  afterEach(() => {
    if (root) act(() => root!.unmount());

    root = null;
    resetRoutedEvents();
    resetObservers();
    resetHostState();
    clearHostGlobals("__cr_engine", "__cr_input", "__cr_native", "__cr_styles", "__cr_viewport");
    invalidateStyleCache();
  });
}

export function el(tag: string, props: Record<string, unknown>, ...children: ReactNode[]): ReactNode {
  const primitive: Record<string, string> = {
    span: "text",
    p: "text",
    input: "textinput",
    textarea: "textinput",
  };

  return createElement(primitive[tag] ?? "box", {__crTag: tag, ...props}, ...children);
}

export async function mount(element: ReactNode): Promise<void> {
  root = await mountRoot(element);
}

export async function rerender(element: ReactNode): Promise<void> {
  await rerenderRoot(root!, element);
}

export function $(id: string): CrElement {
  const found = elementForHandle(handleById(id));
  if (!found) throw new Error(`no element ${id}`);

  return found;
}

export function rowsPage(extra: ReactNode = null): ReactNode {
  return el(
    "section",
    {id: "page", className: "page"},
    el(
      "ul",
      {id: "scroller", className: ["list", "tall"]},
      ...["a", "b", "c", "d", "e"].map((id, i) =>
        el(
          "li",
          {
            key: id,
            id,
            className: i === 0 ? "row first" : "row",
            "data-index": i,
            "data-row-kind": "task",
          },
          `row ${id}`,
        ),
      ),
    ),
    el("input", {id: "field", value: "hello", placeholder: "Name"}),
    el("button", {id: "btn", disabled: true, type: "submit"}, "Save"),
    extra,
  );
}

export function layoutRowsPage(): void {
  native.rects.set(handleById("page"), {x: 0, y: 0, w: 400, h: 300});
  native.rects.set(handleById("scroller"), {x: 10, y: 20, w: 200, h: 100});
  native.content.set(handleById("scroller"), {w: 200, h: 250});
  ["a", "b", "c", "d", "e"].forEach((id, i) => {
    native.rects.set(handleById(id), {x: 10, y: 20 + i * 50, w: 200, h: 50});
  });
  native.rects.set(handleById("field"), {x: 10, y: 130, w: 150, h: 24});
  native.rects.set(handleById("btn"), {x: 170, y: 130, w: 60, h: 24});
}
