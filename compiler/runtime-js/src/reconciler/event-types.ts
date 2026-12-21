import type {CrElement} from "../dom/element.js";
import type {CrFocusCause} from "./pseudo-state.js";

export enum EventPhase {
  None = 0,
  Capturing = 1,
  AtTarget = 2,
  Bubbling = 3,
}

export enum Modifier {
  Shift = 1,
  Control = 2,
  Alt = 4,
  Meta = 8,
  CapsLock = 16,
  NumLock = 32,
  AltGraph = 64,
}

export enum InputVerdict {
  Stopped = 1,
  DefaultPrevented = 2,
}

export type CrWireEvent = {type: string} & Record<string, unknown>;

export type CrWireFields = Readonly<Record<string, unknown>>;

export interface CrEventBase {
  type: string;
  target: CrElement;
  currentTarget: CrElement;
  eventPhase: number;
  bubbles: boolean;
  cancelable: boolean;
  defaultPrevented: boolean;
  isTrusted: boolean;
  timeStamp: number;
  nativeEvent: Record<string, unknown>;
  stopPropagation: () => void;
  stopImmediatePropagation: () => void;
  preventDefault: () => void;
  isPropagationStopped: () => boolean;
  isDefaultPrevented: () => boolean;
  persist: () => void;
}

export interface CrModifierFlags {
  ctrlKey: boolean;
  shiftKey: boolean;
  altKey: boolean;
  metaKey: boolean;
  ctrl: boolean;
  shift: boolean;
  alt: boolean;
  meta: boolean;
  getModifierState: (key: string) => boolean;
}

export interface CrPointerEvent extends CrEventBase, CrModifierFlags {
  clientX: number;
  clientY: number;
  pageX: number;
  pageY: number;
  screenX: number;
  screenY: number;
  offsetX: number;
  offsetY: number;
  movementX: number;
  movementY: number;
  button: number;
  buttons: number;
  detail: number;
  pointerId: number;
  pointerType: string;
  pressure: number;
  width: number;
  height: number;
  tangentialPressure: number;
  tiltX: number;
  tiltY: number;
  twist: number;
  isPrimary: boolean;
  relatedTarget: CrElement | null;
  x: number;
  y: number;
  localX: number;
  localY: number;
  tw: number;
  th: number;
}

export type CrPointerButtonEvent = CrPointerEvent;

export interface CrWheelEvent extends CrPointerEvent {
  deltaX: number;
  deltaY: number;
  deltaZ: number;
  deltaMode: number;
}

export interface CrFocusEvent extends CrEventBase {
  relatedTarget: CrElement | null;
  cause: CrFocusCause;
}

export interface CrKeyboardEvent extends CrEventBase, CrModifierFlags {
  key: string;
  code: string;
  legacyKey: string;
  legacyCode: string;
  location: number;
  repeat: boolean;
  isComposing: boolean;
  keyCode: number;
  which: number;
  charCode: number;
}

export interface CrTextInputEvent extends CrEventBase {
  data: string;
  text: string;
  inputType: string;
}

export interface CrCompositionEvent extends CrEventBase {
  data: string;
  text: string;
}

export interface CrCompositionUpdateEvent extends CrCompositionEvent {
  start: number;
  length: number;
}

export type CrCompositionEndEvent = CrCompositionEvent;

interface CrClipboardData {
  getData(format: string): string;
  setData(format: string, data: string): void;
  types: string[];
}

export interface CrClipboardEvent extends CrEventBase {
  clipboardData: CrClipboardData;
  text: string;
}

export interface CrScrollEvent extends CrEventBase {
  scrollLeft: number;
  scrollTop: number;
}

export interface CrSubmitEvent extends CrEventBase {
  submitter: CrElement | null;
}

export interface CrTextSelection {
  selectionStart: number;
  selectionEnd: number;
}

export interface CrTextChangeEvent extends CrEventBase, CrTextSelection {
  value: string;
}

export interface CrTextSelectEvent extends CrEventBase, CrTextSelection {}
