import {EventPhase} from "../reconciler/event-types.js";
import type {CrEventHandler, CrParent} from "../reconciler/instance-types.js";
import {elementFor} from "./element.js";
import {DOCUMENT_KEY, isRegistered, listenersFor, removeElementListener} from "./listener-registry.js";
import {currentOwnerDocument} from "./owner-document.js";
import {type CrDomNode, isRoot} from "./tree.js";
import type {CrDispatchedEvent, CrDomEvent, CrListenerEntry, CrListenerKey, CrPropagationState} from "./types.js";

type CrAfterListeners = (key: CrListenerKey) => void;

const REACT_PROPS: Readonly<Record<string, readonly string[]>> = {
  dblclick: ["onDoubleClick"],
  input: ["onChange", "onInput"],
  change: ["onChange"],
  focusin: ["onFocus"],
  focusout: ["onBlur"],
  mousedown: ["onMouseDown", "onPointerDown"],
  mouseup: ["onMouseUp", "onPointerUp"],
  mousemove: ["onMouseMove", "onPointerMove"],
};

export function keyElement(key: CrListenerKey): unknown {
  return key === DOCUMENT_KEY ? currentOwnerDocument() : elementFor(key);
}

export function pathFrom(node: CrDomNode): CrListenerKey[] {
  const path: CrListenerKey[] = [];
  for (let step: CrParent | null = node; step; step = isRoot(step) ? null : step.parent) path.push(step);
  path.push(DOCUMENT_KEY);

  return path;
}

function invoke(entry: CrListenerEntry, event: CrDomEvent): void {
  try {
    if (typeof entry.listener === "function") entry.listener(event);
    else entry.listener.handleEvent(event);
  } catch (error) {
    console.error("creact: event listener threw", error);
  }
}

function runListeners(key: CrListenerKey, event: CrDomEvent, state: CrPropagationState, phase: number, capture: boolean): void {
  const list = listenersFor(key, event.type);
  if (list.length === 0) return;

  event.currentTarget = keyElement(key);
  event.eventPhase = phase;
  for (const entry of [...list]) {
    if (entry.capture !== capture || !isRegistered(key, event.type, entry)) continue;

    if (entry.once) removeElementListener(key, event.type, entry.listener, entry.capture);

    const preventedBefore = event.defaultPrevented;
    invoke(entry, event);
    if (entry.passive) event.defaultPrevented = preventedBefore;

    if (state.immediate) return;
  }
}

function runAtTarget(target: CrListenerKey, event: CrDomEvent, state: CrPropagationState, afterListeners?: CrAfterListeners): void {
  if (!state.stopped) runListeners(target, event, state, EventPhase.AtTarget, true);

  if (state.stopped) return;

  runListeners(target, event, state, EventPhase.AtTarget, false);
  afterListeners?.(target);
}

export function propagate(path: readonly CrListenerKey[], event: CrDomEvent, state: CrPropagationState, afterListeners?: CrAfterListeners): void {
  const [target, ...ancestors] = path;
  if (target === undefined) return;

  for (const key of [...ancestors].reverse()) {
    if (state.stopped) break;

    runListeners(key, event, state, EventPhase.Capturing, true);
  }

  runAtTarget(target, event, state, afterListeners);
  for (const key of ancestors) {
    if (!event.bubbles || state.stopped) break;

    runListeners(key, event, state, EventPhase.Bubbling, false);
    afterListeners?.(key);
  }

  event.currentTarget = null;
  event.eventPhase = EventPhase.None;
}

function reactHandlersFor(key: CrListenerKey, type: string): CrEventHandler[] {
  if (key === DOCUMENT_KEY || isRoot(key) || !key.handlers) return [];

  const names = REACT_PROPS[type] ?? [];
  const lowered = `on${type}`;

  return Object.entries(key.handlers)
    .filter(([prop]) => names.includes(prop) || prop.toLowerCase() === lowered)
    .map(([, handler]) => handler);
}

function runReactHandlers(key: CrListenerKey, event: CrDomEvent, type: string, state: CrPropagationState): void {
  for (const handler of reactHandlersFor(key, type)) {
    if (state.stopped) return;

    event.currentTarget = keyElement(key);
    try {
      handler(event);
    } catch (error) {
      console.error("creact: event handler threw", error);
    }
  }
}

function defineOn(event: object, name: string, value: unknown): void {
  try {
    Object.defineProperty(event, name, {
      value,
      writable: true,
      configurable: true,
      enumerable: true,
    });
  } catch {}
}

function chainMethod(event: CrDomEvent, name: string, before: () => void): void {
  const original = event[name];
  const bound = typeof original === "function" ? (original as () => void).bind(event) : null;
  defineOn(event, name, () => {
    before();
    bound?.();
  });
}

function prepareDispatchedEvent(event: CrDomEvent, node: CrDomNode, path: readonly CrListenerKey[], state: CrPropagationState): void {
  defineOn(event, "target", keyElement(node));
  defineOn(event, "bubbles", event.bubbles === true);
  defineOn(event, "defaultPrevented", event.defaultPrevented === true);
  chainMethod(event, "stopPropagation", () => {
    state.stopped = true;
  });
  chainMethod(event, "stopImmediatePropagation", () => {
    state.stopped = state.immediate = true;
  });
  chainMethod(event, "preventDefault", () => defineOn(event, "defaultPrevented", true));
  if (typeof event.composedPath !== "function") defineOn(event, "composedPath", () => path.map(keyElement));
}

export function dispatchElementEvent(node: CrDomNode, input: CrDispatchedEvent): boolean {
  const path = pathFrom(node);
  const state: CrPropagationState = {stopped: false, immediate: false};
  const event = input as CrDomEvent;
  prepareDispatchedEvent(event, node, path, state);
  propagate(path, event, state, (key) => runReactHandlers(key, event, input.type, state));

  return !event.defaultPrevented;
}
