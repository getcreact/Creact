import {writeDomFields} from "./dom-event-fields.js";
import type {CrEventSpec} from "./event-specs.js";
import {eventTargetFor} from "./event-target.js";
import {type CrWireEvent, EventPhase} from "./event-types.js";
import {stringField} from "./wire-event.js";

type CrEventShape = Pick<CrEventSpec, "type" | "bubbles" | "cancelable">;

export class CrSyntheticEvent {
  [field: string]: unknown;

  type: string;
  target: unknown;
  currentTarget: unknown = null;
  eventPhase: number = EventPhase.None;
  bubbles: boolean;
  cancelable: boolean;
  defaultPrevented: boolean;
  isTrusted = true;
  timeStamp = 0;
  nativeEvent: CrWireEvent;

  private propagationStopped = false;

  private immediatePropagationStopped = false;

  constructor(shape: CrEventShape, wire: CrWireEvent, target: unknown, fields?: Record<string, unknown>) {
    if (fields) Object.assign(this, fields);
    else writeDomFields(this, wire);
    this.type = shape.type;
    this.bubbles = shape.bubbles;
    this.cancelable = shape.cancelable;
    this.nativeEvent = wire;
    this.target = target;
    this.defaultPrevented = false;
  }

  preventDefault(): void {
    if (this.cancelable) this.defaultPrevented = true;
  }

  stopPropagation(): void {
    this.propagationStopped = true;
  }

  stopImmediatePropagation(): void {
    this.propagationStopped = true;
    this.immediatePropagationStopped = true;
  }

  isPropagationStopped(): boolean {
    return this.propagationStopped;
  }

  isImmediatePropagationStopped(): boolean {
    return this.immediatePropagationStopped;
  }

  isDefaultPrevented(): boolean {
    return this.defaultPrevented;
  }

  persist(): void {}

  get returnValue(): boolean {
    return !this.defaultPrevented;
  }

  get srcElement(): unknown {
    return this.target;
  }
}

function clipboardDataFor(text: string): {
  getData(format: string): string;
  setData(): void;
  types: string[];
} {
  return {
    getData: (format: string) => (format === "text/plain" || format === "text" || format === "Text" ? text : ""),
    setData: () => {},
    types: text.length > 0 ? ["text/plain"] : [],
  };
}

function keyPressCharCode(key: string): number {
  if (key === "Enter") return 13;

  return key.length === 1 ? key.charCodeAt(0) : 0;
}

export function createSyntheticEvent(spec: CrEventSpec, wire: CrWireEvent, targetHandle: number, fields?: Record<string, unknown>): CrSyntheticEvent {
  const event = new CrSyntheticEvent(spec, wire, eventTargetFor(targetHandle), fields);
  switch (spec.type) {
    case "keypress":
      event.charCode = event.keyCode = event.which = keyPressCharCode(stringField(wire.key, ""));
      break;
    case "copy":
    case "cut":
    case "paste":
      event.clipboardData = clipboardDataFor(stringField(wire.text, ""));
      break;
    case "beforeinput":
    case "input":
      event.inputType ??= "insertText";
      break;
  }

  return event;
}
