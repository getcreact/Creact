import {afterEach, beforeEach} from "bun:test";

import {getDocument, getWindow} from "../../src/web/dom.js";
import type {WebEngine} from "../../src/web/engine/engine.js";
import type {WebInput} from "../../src/web/input/input.js";
import type {StubElement} from "./stub-element.js";
import {installStubWindow, type StubWindow} from "./stub-window.js";

type CrSentEvent = {type: string} & Record<string, unknown>;

interface Harness {
  win: StubWindow;
  stage: StubElement;
  engine: WebEngine;
  input: WebInput;
  events: {handle: number; event: CrSentEvent}[];
  create: (type: string, props: Record<string, unknown>) => number;
  el: (handle: number) => StubElement;
  keydown: (init: Record<string, unknown>) => void;
  mousedown: (handle: number, init?: Record<string, unknown>) => void;
  mouseup: (handle: number, init?: Record<string, unknown>) => void;
  child: (parent: number, type: string, props: Record<string, unknown>) => number;
  mousemove: (handle: number, x: number, y: number) => void;
  mouseleave: (x?: number, y?: number) => void;
}

let win: StubWindow;

export function installStubWindowPerTest(): void {
  beforeEach(() => {
    win = installStubWindow();
  });

  afterEach(() => {
    win.restore();
  });
}

export async function makeHarness(scale = 1): Promise<Harness> {
  const doc = win.doc;
  const {WebEngine} = await import("../../src/web/engine/engine.js");
  const {WebInput} = await import("../../src/web/input/input.js");

  const stage = doc.createElement("div");
  doc.body.appendChild(stage);

  const engine = new WebEngine({document: getDocument(), stage, assetsBase: "/ui"});
  const input = new WebInput({
    document: getDocument(),
    window: getWindow(),
    engine,
    stage: stage,
    getScale: () => scale,
  });

  const events: {handle: number; event: CrSentEvent}[] = [];
  input.subscribe((handle: number, json: string) => {
    events.push({handle, event: JSON.parse(json)});

    return false;
  });

  const rootHandle = engine.createPrimitive("box", "{}");
  engine.setRoot(rootHandle);

  const child = (parent: number, type: string, props: Record<string, unknown>): number => {
    const handle = engine.createPrimitive(type, JSON.stringify(props));
    engine.appendChild(parent, handle);

    return handle;
  };

  const el = (handle: number): StubElement => {
    const node = engine.node(handle);
    if (!node) throw new Error(`no web node for handle ${handle}`);

    return node.element as unknown as StubElement;
  };

  const mouseButton =
    (type: string) =>
    (handle: number, init: Record<string, unknown> = {}): void =>
      stage.fire(type, {target: el(handle), clientX: 5, clientY: 5, button: 0, ...init});

  return {
    win,
    stage,
    engine,
    input,
    events,
    create: (type, props) => child(rootHandle, type, props),
    el,
    keydown: (init) => win.fire("keydown", init),
    mousedown: mouseButton("mousedown"),
    mouseup: mouseButton("mouseup"),
    child,
    mousemove: (handle: number, x: number, y: number) => stage.fire("mousemove", {target: el(handle), clientX: x, clientY: y}),
    mouseleave: (x = 0, y = 0) => stage.fire("mouseleave", {target: stage, clientX: x, clientY: y}),
  };
}

export const typesOf = (h: Harness, handle: number): string[] => h.events.filter((e) => e.handle === handle).map((e) => e.event.type);

export const sentOf = (h: Harness, type: string) => h.events.filter((e) => e.event.type === type);

export function pathTo(h: Harness, handle: number): number[] {
  const path: number[] = [];
  for (let n = h.engine.node(handle); n; n = n.parent) path.push(n.handle);

  return path;
}
