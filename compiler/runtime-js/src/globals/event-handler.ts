import type {CrEvent} from "./event.js";
import type {CrEventTarget} from "./event-target.js";
import {isCallback} from "./listener-callback.js";

interface CrHandlerSlot {
  value: unknown;
  readonly wrapper: (event: CrEvent) => void;
}

const handlerSlots = new WeakMap<object, Map<string, CrHandlerSlot>>();

function slotsOf(target: object): Map<string, CrHandlerSlot> {
  let slots = handlerSlots.get(target);
  if (!slots) {
    slots = new Map();
    handlerSlots.set(target, slots);
  }

  return slots;
}

function handlerSlot(target: CrEventTarget, value: unknown): CrHandlerSlot {
  const slot: CrHandlerSlot = {
    value,
    wrapper: (event: CrEvent): void => {
      const current = slot.value;
      if (typeof current !== "function") return;

      if (current.call(target, event) === false) event.preventDefault();
    },
  };

  return slot;
}

function setHandler(target: CrEventTarget, type: string, value: unknown): void {
  const slots = slotsOf(target);
  const existing = slots.get(type);
  if (!isCallback(value)) {
    if (existing) target.removeEventListener(type, existing.wrapper);
    slots.delete(type);

    return;
  }

  if (existing) {
    existing.value = value;

    return;
  }

  const slot = handlerSlot(target, value);
  slots.set(type, slot);
  target.addEventListener(type, slot.wrapper);
}

export default function defineEventHandler(proto: object, type: string): void {
  Object.defineProperty(proto, `on${type}`, {
    configurable: true,
    enumerable: true,
    get(this: CrEventTarget): unknown {
      return handlerSlots.get(this)?.get(type)?.value ?? null;
    },
    set(this: CrEventTarget, value: unknown): void {
      setHandler(this, type, value);
    },
  });
}
