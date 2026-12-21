import performanceNow from "../globals/webidl/clock.js";
import {eventTargetFor} from "./event-target.js";
import {type CrWireFields, Modifier} from "./event-types.js";
import {modifierBits, numberField, stringField} from "./wire-event.js";

type CrDomFields = Record<string, unknown> & {timeStamp: number};

const MODIFIER_STATE: unique symbol = Symbol("modifierState");

const MODIFIER_KEYS: Readonly<Record<string, Modifier>> = {
  Shift: Modifier.Shift,
  Control: Modifier.Control,
  Alt: Modifier.Alt,
  Meta: Modifier.Meta,
  OS: Modifier.Meta,
  CapsLock: Modifier.CapsLock,
  NumLock: Modifier.NumLock,
  AltGraph: Modifier.AltGraph,
};

enum KeyLocation {
  Standard = 0,
  Left = 1,
  Right = 2,
  Numpad = 3,
}

const SIDED_KEY_CODE = /^(?:Shift|Control|Alt|Meta|OS)(Left|Right)$/;

const ROUTING_FIELDS: ReadonlySet<string> = new Set(["path", "local", "mods", "t", "echo", "window", "type", "seq"]);

const KEY_CODES: Readonly<Record<string, number>> = {
  Backspace: 8,
  Tab: 9,
  Enter: 13,
  Shift: 16,
  Control: 17,
  Alt: 18,
  Pause: 19,
  CapsLock: 20,
  Escape: 27,
  " ": 32,
  PageUp: 33,
  PageDown: 34,
  End: 35,
  Home: 36,
  ArrowLeft: 37,
  ArrowUp: 38,
  ArrowRight: 39,
  ArrowDown: 40,
  Insert: 45,
  Delete: 46,
  Meta: 91,
  ContextMenu: 93,
  NumLock: 144,
  ScrollLock: 145,
};

function keyLocation(code: string): KeyLocation {
  if (code.startsWith("Numpad")) return KeyLocation.Numpad;

  const side = SIDED_KEY_CODE.exec(code)?.[1];
  if (side === undefined) return KeyLocation.Standard;

  return side === "Left" ? KeyLocation.Left : KeyLocation.Right;
}

function legacyKeyCode(key: string, code: string): number {
  const known = KEY_CODES[key];
  if (known !== undefined) return known;

  if (/^Key[A-Z]$/.test(code)) return code.charCodeAt(3);

  if (/^Digit[0-9]$/.test(code)) return code.charCodeAt(5);

  if (/^Numpad[0-9]$/.test(code)) return 96 + Number(code.charAt(6));

  const fn = /^F([1-9]|1[0-9]|2[0-4])$/.exec(key);
  if (fn) return 111 + Number(fn[1]);

  return key.length === 1 ? key.toUpperCase().charCodeAt(0) : 0;
}

function getModifierState(this: {[MODIFIER_STATE]?: unknown}, name: string): boolean {
  const mods = numberField(this[MODIFIER_STATE], 0);

  return (mods & (MODIFIER_KEYS[name] ?? 0)) !== 0;
}

function modifierFields(out: Record<PropertyKey, unknown>, mods: number): void {
  out.shiftKey = out.shift = (mods & Modifier.Shift) !== 0;
  out.ctrlKey = out.ctrl = (mods & Modifier.Control) !== 0;
  out.altKey = out.alt = (mods & Modifier.Alt) !== 0;
  out.metaKey = out.meta = (mods & Modifier.Meta) !== 0;
  out[MODIFIER_STATE] = mods;
  out.getModifierState = getModifierState;
}

function pointerFields(out: Record<string, unknown>, wire: CrWireFields, x: number, y: number): void {
  out.clientX = out.pageX = out.screenX = x;
  out.clientY = out.pageY = out.screenY = y;
  out.offsetX = numberField(wire.localX, 0);
  out.offsetY = numberField(wire.localY, 0);
  out.button = numberField(wire.button, -1);
  out.buttons = numberField(wire.buttons, 0);
  out.detail = numberField(wire.detail, 0);
  out.pointerId = numberField(wire.pointerId, 0);
  out.pointerType = stringField(wire.pointerType, "mouse");
  out.pressure = numberField(wire.pressure, 0);
  out.width = out.height = 1;
  out.tangentialPressure = out.tiltX = out.tiltY = out.twist = 0;
  out.isPrimary = true;
  out.movementX = out.movementY = 0;
  out.relatedTarget = null;
}

function keyFields(out: Record<string, unknown>, wire: CrWireFields, key: string): void {
  const code = stringField(wire.code, "");
  out.code = code;
  out.location = keyLocation(code);
  out.repeat = wire.repeat === true;
  out.isComposing = false;
  out.legacyKey = stringField(wire.legacyKey, key);
  out.legacyCode = stringField(wire.legacyCode, code);
  out.keyCode = out.which = legacyKeyCode(key, code);
  out.charCode = 0;
}

export function domFieldsFromWire(wire: CrWireFields): CrDomFields {
  const out: CrDomFields = {timeStamp: 0};
  writeDomFields(out, wire);

  return out;
}

export function writeDomFields(out: Record<string, unknown>, wire: CrWireFields): void {
  for (const name in wire) if (!ROUTING_FIELDS.has(name)) out[name] = wire[name];

  modifierFields(out, modifierBits(wire));
  out.timeStamp = numberField(wire.t, performanceNow());

  if (typeof wire.x === "number" && typeof wire.y === "number") pointerFields(out, wire, wire.x, wire.y);

  if (typeof wire.deltaY === "number") {
    out.deltaX = numberField(wire.deltaX, 0);
    out.deltaZ = 0;
    out.deltaMode = numberField(wire.deltaMode, 0);
  }

  if (typeof wire.key === "string") keyFields(out, wire, wire.key);

  if (typeof wire.text === "string") out.data = wire.text;

  if (typeof wire.relatedTarget === "number") {
    out.relatedTarget = wire.relatedTarget > 0 ? eventTargetFor(wire.relatedTarget) : null;
  }
}
