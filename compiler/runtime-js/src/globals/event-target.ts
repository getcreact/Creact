import {watchSignal} from "./abort-algorithm.js";
import {CrCustomEvent} from "./custom-event.js";
import {CrDOMException} from "./dom-exception.js";
import {CrEvent, eventState} from "./event.js";
import {callListener, isCallback, optionsObject} from "./listener-callback.js";
import {type CrEventCallback, type CrEventState, type CrListenerOptions, EventPhase} from "./types.js";
import {defineTag, installMissing} from "./webidl/define.js";

interface CrEventListener {
  readonly callback: CrEventCallback;
  readonly capture: boolean;
  readonly once: boolean;
  readonly passive: boolean;
  removed: boolean;
}

type CrListenerMap = Map<string, CrEventListener[]>;

const listenerMaps = new WeakMap<object, CrListenerMap>();

function listenersOf(target: object): CrListenerMap {
  let map = listenerMaps.get(target);
  if (!map) {
    map = new Map();
    listenerMaps.set(target, map);
  }

  return map;
}

function capturePhase(options: boolean | CrListenerOptions | undefined): boolean {
  return typeof options === "object" && options !== null ? Boolean(options.capture) : Boolean(options);
}

function findListener(list: readonly CrEventListener[] | undefined, callback: CrEventCallback, capture: boolean): CrEventListener | undefined {
  return list?.find((listener) => listener.callback === callback && listener.capture === capture);
}

export function hasListeners(target: object, type: string): boolean {
  return listenerMaps.get(target)?.has(type) ?? false;
}

function removeListener(map: CrListenerMap, type: string, listener: CrEventListener): void {
  listener.removed = true;
  const list = map.get(type);
  if (!list) return;

  const index = list.indexOf(listener);
  if (index >= 0) list.splice(index, 1);

  if (list.length === 0) map.delete(type);
}

function reportListenerError(error: unknown): void {
  const globals = globalThis as {
    reportError?: (error: unknown) => void;
    console?: {error?: (...args: unknown[]) => void};
  };
  try {
    if (typeof globals.reportError === "function") globals.reportError(error);
    else globals.console?.error?.(error);
  } catch {}
}

function invokeListener(target: CrEventTarget, listener: CrEventListener, event: CrEvent, state: CrEventState): void {
  if (listener.passive) state.inPassive = true;
  try {
    callListener(target, listener.callback, event);
  } catch (error) {
    reportListenerError(error);
  }
  state.inPassive = false;
}

function invokePhase(target: CrEventTarget, event: CrEvent, state: CrEventState, capture: boolean): void {
  const map = listenerMaps.get(target);
  const list = map?.get(state.type);
  if (!map || !list) return;

  for (const listener of list.slice()) {
    if (listener.removed || listener.capture !== capture) continue;

    if (listener.once) removeListener(map, state.type, listener);

    invokeListener(target, listener, event, state);
    if (state.stopImmediate) return;
  }
}

function startDispatch(target: CrEventTarget, state: CrEventState): void {
  state.dispatching = true;
  state.target = target;
  state.currentTarget = target;
  state.phase = EventPhase.AtTarget;
}

function finishDispatch(state: CrEventState): void {
  state.dispatching = false;
  state.phase = EventPhase.None;
  state.currentTarget = null;
  state.stop = false;
  state.stopImmediate = false;
}

export class CrEventTarget {
  addEventListener(type: string, callback: CrEventCallback | null | undefined, options?: boolean | CrListenerOptions): void {
    if (!isCallback(callback)) return;

    const {signal, once, passive} = optionsObject(options);
    if ((signal as {aborted?: boolean} | null | undefined)?.aborted) return;

    const key = String(type);
    const capture = capturePhase(options);
    const map = listenersOf(this);
    if (findListener(map.get(key), callback, capture)) return;

    const listener: CrEventListener = {callback, capture, once: Boolean(once), passive: Boolean(passive), removed: false};
    const list = map.get(key);
    if (list) list.push(listener);
    else map.set(key, [listener]);

    if (signal) watchSignal(signal, () => removeListener(map, key, listener));
  }

  removeEventListener(type: string, callback: CrEventCallback | null | undefined, options?: boolean | CrListenerOptions): void {
    if (!isCallback(callback)) return;

    const map = listenerMaps.get(this);
    const key = String(type);
    const found = findListener(map?.get(key), callback, capturePhase(options));
    if (map && found) removeListener(map, key, found);
  }

  dispatchEvent(event: CrEvent): boolean {
    const state = eventState(event);
    if (!state) throw new TypeError("Failed to execute 'dispatchEvent': parameter 1 is not of type 'Event'.");

    if (state.dispatching) throw new CrDOMException("The event is already being dispatched.", "InvalidStateError");

    startDispatch(this, state);
    try {
      if (!state.stop) invokePhase(this, event, state, true);
      if (!state.stop) invokePhase(this, event, state, false);
    } finally {
      finishDispatch(state);
    }

    return !state.canceled;
  }
}

defineTag(CrEventTarget.prototype, "EventTarget");

export function installEventTarget(globals: object): void {
  installMissing(globals, {Event: CrEvent, CustomEvent: CrCustomEvent, EventTarget: CrEventTarget});
}
