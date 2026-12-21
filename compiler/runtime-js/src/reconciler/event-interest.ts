import type {CrInputShim} from "../types/shims.js";
import {EVENT_PROP_PREFIX} from "./event-handlers.js";
import type {CrEventHandlerMap} from "./instance-types.js";

export const QUIET_PROPS: readonly string[] = [
  "onWheel",
  "onTransitionRun",
  "onTransitionStart",
  "onTransitionEnd",
  "onTransitionCancel",
  "onAnimationStart",
  "onAnimationIteration",
  "onAnimationEnd",
  "onAnimationCancel",
];

export function quietTypeOfProp(prop: string): string {
  return prop.slice(EVENT_PROP_PREFIX.length).toLowerCase();
}

const QUIET_UNTIL_HEARD: readonly string[] = QUIET_PROPS.map(quietTypeOfProp);

type CrHandlerInterest = (handlers: CrEventHandlerMap) => void;

function ignoreHandlers(): void {}

const heard = new Set<string>();

let input: CrInputShim | null = null;

function sendQuietTypes(): void {
  input?.setQuietEvents?.(QUIET_UNTIL_HEARD.filter((type) => !heard.has(type)).join(" "));
}

export function noteEventListener(type: string): void {
  if (heard.has(type) || !QUIET_UNTIL_HEARD.includes(type)) return;

  heard.add(type);
  sendQuietTypes();
}

export let noteEventHandlers: CrHandlerInterest = ignoreHandlers;

export function setHandlerInterest(next: CrHandlerInterest): void {
  noteEventHandlers = next;
}

export function startQuietEvents(next: CrInputShim): void {
  input = next;
  sendQuietTypes();
}

export function forgetHeardEvents(): void {
  heard.clear();
}

export function stopQuietEvents(): void {
  input?.setQuietEvents?.("");
  input = null;
}
