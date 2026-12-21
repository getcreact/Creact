import type {CrFocusCause} from "../../reconciler/pseudo-state.js";
import {sdlCodeName, sdlKeyName} from "../keys.js";
import type {CrDomEventLike, CrPoint} from "../types.js";
import {Modifier, type CrWireEvent} from "../../reconciler/event-types.js";
import type {CrSelectionRange, CrVerdict} from "./types.js";

type CrTextWireType = "textInput" | "compositionStart" | "compositionEnd" | "copy" | "cut" | "paste";

export const NO_BUTTON = -1;

export const OFF_NODE: CrPoint = {x: -1, y: -1};

export const NO_VERDICT: CrVerdict = {stopped: false, defaultPrevented: false};

const UNREPORTED_IME_OFFSET = -1;

const LOCK_MODIFIERS: ReadonlyArray<readonly [string, Modifier]> = [
  ["CapsLock", Modifier.CapsLock],
  ["NumLock", Modifier.NumLock],
  ["AltGraph", Modifier.AltGraph],
];

export function roundToHundredths(value: number): number {
  return Math.round(value * 100) / 100;
}

function modifierState(event: CrDomEventLike, name: string): boolean {
  try {
    return event.getModifierState?.(name) === true;
  } catch {
    return false;
  }
}

export function modifiersOf(event: CrDomEventLike): number {
  let modifiers = 0;
  if (event.shiftKey === true) modifiers |= Modifier.Shift;
  if (event.ctrlKey === true) modifiers |= Modifier.Control;
  if (event.altKey === true) modifiers |= Modifier.Alt;
  if (event.metaKey === true) modifiers |= Modifier.Meta;
  for (const [name, modifier] of LOCK_MODIFIERS) {
    if (modifierState(event, name)) modifiers |= modifier;
  }

  return modifiers;
}

export function timeOf(event: CrDomEventLike): number | undefined {
  return typeof event.timeStamp === "number" ? event.timeStamp : undefined;
}

export function keyWire(type: "keyDown" | "keyUp", event: CrDomEventLike): CrWireEvent {
  const key = event.key ?? "";
  const code = event.code ?? "";

  return {
    type,
    key,
    code,
    legacyKey: sdlKeyName(key, code, event.shiftKey === true),
    legacyCode: sdlCodeName(key, code),
    repeat: event.repeat === true,
    mods: modifiersOf(event),
    t: timeOf(event),
  };
}

export function textWire(type: CrTextWireType, text: string): CrWireEvent {
  return {type, text};
}

export function compositionUpdateWire(text: string): CrWireEvent {
  return {
    type: "compositionUpdate",
    text,
    start: UNREPORTED_IME_OFFSET,
    length: UNREPORTED_IME_OFFSET,
  };
}

export function changeWire(value: string, selection: CrSelectionRange): CrWireEvent {
  return {type: "change", value, selectionStart: selection.start, selectionEnd: selection.end};
}

export function selectWire(selection: CrSelectionRange): CrWireEvent {
  return {type: "select", selectionStart: selection.start, selectionEnd: selection.end};
}

export function focusWire(type: "focus" | "blur", cause: CrFocusCause, related: number): CrWireEvent {
  return {type, cause, relatedTarget: related};
}

export function scrollWire(scrollLeft: number, scrollTop: number): CrWireEvent {
  return {type: "scroll", scrollLeft, scrollTop};
}
