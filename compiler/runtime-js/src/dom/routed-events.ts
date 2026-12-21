import {inputVerdict} from "../reconciler/input-verdict.js";
import type {CrInstance} from "../reconciler/instance-types.js";
import {nodeForHandle, onNodeForgotten} from "../reconciler/node-registry.js";
import {domFieldsFromWire} from "../reconciler/dom-event-fields.js";
import {type CrWireEvent, EventPhase} from "../reconciler/event-types.js";
import {parseWireEvent} from "../reconciler/wire-event.js";
import {elementForHandle} from "./element.js";
import {keyElement, pathFrom, propagate} from "./listener-dispatch.js";
import {clearListeners, DOCUMENT_KEY, forgetListenersOf, hasElementListeners, isListenedType} from "./listener-registry.js";
import {capturedHandle, clearCaptures, forgetCapture, forgetCapturesOn, hasCaptures, PRIMARY_POINTER, releaseCapturesOf} from "./pointer-capture.js";
import {type CrDomNode, domNodeForHandle} from "./tree.js";
import type {CrDomEvent, CrListenerKey, CrPropagationState} from "./types.js";

const DOM_TYPES: Readonly<Record<string, readonly string[]>> = {
  pointerDown: ["pointerdown", "mousedown"],
  pointerUp: ["pointerup", "mouseup"],
  pointerMove: ["pointermove", "mousemove"],
  pointerCancel: ["pointercancel"],
  pointerOver: ["pointerover", "mouseover"],
  pointerOut: ["pointerout", "mouseout"],
  pointerEnter: ["pointerenter", "mouseenter"],
  pointerLeave: ["pointerleave", "mouseleave"],
  auxClick: ["auxclick"],
  doubleClick: ["dblclick"],
  dblClick: ["dblclick"],
  contextMenu: ["contextmenu"],
  keyDown: ["keydown"],
  keyUp: ["keyup"],
  focus: ["focus", "focusin"],
  blur: ["blur", "focusout"],
  textInput: ["beforeinput"],
  change: ["input", "change"],
  compositionUpdate: ["compositionupdate"],
  compositionEnd: ["compositionend"],
  compositionStart: ["compositionstart"],
};

const NON_BUBBLING: ReadonlySet<string> = new Set(["focus", "blur", "pointerenter", "pointerleave", "mouseenter", "mouseleave", "scroll", "load", "error"]);

const SINGLE_NODE: ReadonlySet<string> = new Set(["pointerEnter", "pointerLeave"]);

const CAPTURE_ROUTED: ReadonlySet<string> = new Set(["pointerMove", "pointerUp", "pointerCancel"]);

const WIRE_TYPE_PREFIX = '{"type":"';

let subscription: number | null = null;

let lastJSON = "";
let lastTarget = 0;
let lastPath: ReadonlySet<number> = new Set();

export function syncSubscription(): void {
  const wanted = hasElementListeners() || hasCaptures();
  const input = globalThis.__cr_input;
  if (wanted && subscription === null && input) subscription = input.subscribe(onRoutedEvent);
  else if (!wanted && subscription !== null) {
    input?.unsubscribe(subscription);
    subscription = null;
  }
}

function makeEvent(type: string, raw: CrWireEvent, target: CrDomNode, path: readonly CrListenerKey[], state: CrPropagationState): CrDomEvent {
  const event: CrDomEvent = {
    ...domFieldsFromWire(raw),
    type,
    target: keyElement(target),
    currentTarget: null,
    eventPhase: EventPhase.None,
    bubbles: !NON_BUBBLING.has(type),
    cancelable: true,
    defaultPrevented: raw.defaultPrevented === true,
    isTrusted: true,
    preventDefault() {
      event.defaultPrevented = true;
    },
    stopPropagation() {
      state.stopped = true;
    },
    stopImmediatePropagation() {
      state.stopped = state.immediate = true;
    },
    composedPath: () => path.map(keyElement),
  };
  if (typeof raw.relatedTarget === "number") {
    event.relatedTarget = raw.relatedTarget > 0 ? elementForHandle(raw.relatedTarget) : null;
  }

  return event;
}

function pointerIdOf(raw: CrWireEvent): number {
  if (typeof raw.pointerId === "number") return raw.pointerId;

  return typeof raw.id === "number" ? raw.id : PRIMARY_POINTER;
}

function capturingNode(raw: CrWireEvent): CrDomNode | undefined {
  if (!CAPTURE_ROUTED.has(raw.type)) return undefined;

  const handle = capturedHandle(pointerIdOf(raw));

  return handle === undefined ? undefined : nodeForHandle(handle);
}

function targetNodeFor(handle: number, raw: CrWireEvent): CrDomNode | null {
  return capturingNode(raw) ?? domNodeForHandle(handle);
}

function hostHandlesOf(path: readonly CrListenerKey[]): ReadonlySet<number> {
  const handles = new Set<number>();
  for (const key of path) if (key !== DOCUMENT_KEY) handles.add(key.hostHandle);

  return handles;
}

function domTypesOf(wireType: string): readonly string[] {
  return DOM_TYPES[wireType] ?? [wireType.toLowerCase()];
}

function wireTypeOf(json: string): string | null {
  if (!json.startsWith(WIRE_TYPE_PREFIX)) return parseWireEvent(json)?.type ?? null;

  return json.slice(WIRE_TYPE_PREFIX.length, json.indexOf('"', WIRE_TYPE_PREFIX.length));
}

function isHeard(json: string): boolean {
  if (hasCaptures()) return true;

  const type = wireTypeOf(json);

  return type !== null && domTypesOf(type).some(isListenedType);
}

function isRepeatFromAncestor(handle: number, json: string, raw: CrWireEvent): boolean {
  const repeat = json === lastJSON && handle !== lastTarget && lastPath.has(handle);

  return repeat && !SINGLE_NODE.has(raw.type);
}

function settleCapture(raw: CrWireEvent): void {
  if (raw.type === "pointerUp" || raw.type === "pointerCancel") releaseCapturesOf(pointerIdOf(raw));
  else if (raw.type === "lostPointerCapture") forgetCapture(pointerIdOf(raw));
}

function onRoutedEvent(handle: number, json: string): number {
  if (!isHeard(json)) return 0;

  const raw = parseWireEvent(json);
  if (!raw || isRepeatFromAncestor(handle, json, raw)) return 0;

  const target = targetNodeFor(handle, raw);
  const path = target ? pathFrom(target) : [];
  lastJSON = json;
  lastTarget = handle;
  lastPath = hostHandlesOf(path);
  if (!target) return 0;

  let stopped = false;
  let prevented = false;
  for (const domType of domTypesOf(raw.type)) {
    const state: CrPropagationState = {stopped: false, immediate: false};
    const event = makeEvent(domType, raw, target, path, state);
    propagate(path, event, state);
    stopped ||= state.stopped;
    prevented ||= event.defaultPrevented;
  }

  settleCapture(raw);

  return inputVerdict(stopped, prevented);
}

function forgetNode(node: CrInstance): void {
  const hadListeners = forgetListenersOf(node);
  const hadCaptures = forgetCapturesOn(node.hostHandle);
  if (hadListeners || hadCaptures) syncSubscription();
}

onNodeForgotten(forgetNode);

export function resetRoutedEvents(): void {
  if (subscription !== null) globalThis.__cr_input?.unsubscribe(subscription);

  subscription = null;
  clearListeners();
  clearCaptures();
  lastJSON = "";
  lastTarget = 0;
  lastPath = new Set();
}
