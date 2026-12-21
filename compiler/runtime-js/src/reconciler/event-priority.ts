import {ContinuousEventPriority, DefaultEventPriority, DiscreteEventPriority} from "react-reconciler/constants.js";

const NO_UPDATE_PRIORITY = 0;

const CONTINUOUS_EVENTS: ReadonlySet<string> = new Set([
  "pointermove",
  "pointerover",
  "pointerout",
  "pointerenter",
  "pointerleave",
  "mousemove",
  "mouseover",
  "mouseout",
  "mouseenter",
  "mouseleave",
  "wheel",
  "scroll",
]);

let updatePriority = NO_UPDATE_PRIORITY;

let eventPriority: number = DefaultEventPriority;

export function priorityForEvent(eventType: string): number {
  return CONTINUOUS_EVENTS.has(eventType) ? ContinuousEventPriority : DiscreteEventPriority;
}

export function runWithEventPriority(priority: number, run: () => void): void {
  const previous = eventPriority;
  eventPriority = priority;
  try {
    run();
  } finally {
    eventPriority = previous;
  }
}

export function getCurrentEventPriority(): number {
  return eventPriority;
}

export function resolveUpdatePriority(): number {
  return updatePriority !== NO_UPDATE_PRIORITY ? updatePriority : eventPriority;
}

export function setCurrentUpdatePriority(priority: number): void {
  updatePriority = priority;
}

export function getCurrentUpdatePriority(): number {
  return updatePriority;
}
