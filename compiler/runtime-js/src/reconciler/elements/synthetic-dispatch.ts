import {DiscreteEventPriority} from "react-reconciler/constants.js";
import performanceNow from "../../globals/webidl/clock.js";
import {runWithEventPriority} from "../event-priority.js";
import {handlerPropFor} from "../event-specs.js";
import {flushCommands} from "../host-ops.js";
import type {CrInstance} from "../instance-types.js";
import {publicInstanceFor} from "../public-instance.js";
import {flushSyncWork} from "../sync-work.js";
import {CrSyntheticEvent} from "../synthetic-event.js";
import {EventPhase} from "../event-types.js";
import {isMounted, reactPathFrom} from "./element-tree.js";

export interface CrDispatchOutcome {
  readonly defaultPrevented: boolean;
}

function syntheticEventFor(node: CrInstance, type: string, init: Record<string, unknown>, bubbles: boolean): CrSyntheticEvent {
  const shape = {type, bubbles, cancelable: true};
  const target = init.target ?? publicInstanceFor(node);

  return new CrSyntheticEvent(shape, {type, ...init}, target, {
    timeStamp: performanceNow(),
    ...init,
  });
}

function phaseAt(index: number, away: number): number {
  return index === 0 ? EventPhase.AtTarget : away;
}

function runSyntheticHandler(node: CrInstance, prop: string, event: CrSyntheticEvent, phase: number): void {
  const handler = node.handlers?.[prop];
  if (!handler) return;

  event.currentTarget = publicInstanceFor(node);
  event.eventPhase = phase;
  try {
    handler(event);
  } catch (err) {
    console.error(`creact: ${prop} handler threw`, err);
  }
}

function runCapturePhase(path: readonly CrInstance[], prop: string, event: CrSyntheticEvent): void {
  const captureProp = `${prop}Capture`;
  for (let i = path.length - 1; i >= 0 && !event.isPropagationStopped(); i--) {
    const node = path[i];
    if (node) runSyntheticHandler(node, captureProp, event, phaseAt(i, EventPhase.Capturing));
  }
}

function runBubblePhase(path: readonly CrInstance[], prop: string, event: CrSyntheticEvent): void {
  const last = event.bubbles ? path.length : 1;
  for (let i = 0; i < last && !event.isPropagationStopped(); i++) {
    const node = path[i];
    if (node) runSyntheticHandler(node, prop, event, phaseAt(i, EventPhase.Bubbling));
  }
}

function propagateSynthetic(node: CrInstance, prop: string, event: CrSyntheticEvent): void {
  const path = reactPathFrom(node);
  runCapturePhase(path, prop, event);
  runBubblePhase(path, prop, event);
  event.currentTarget = null;
  event.eventPhase = EventPhase.None;
}

export function dispatchSynthetic(node: CrInstance, type: string, init: Record<string, unknown> = {}, bubbles = true): CrDispatchOutcome {
  const event = syntheticEventFor(node, type, init, bubbles);
  runWithEventPriority(DiscreteEventPriority, () => propagateSynthetic(node, handlerPropFor(type), event));
  flushSyncWork();
  flushCommands();

  return {defaultPrevented: event.defaultPrevented};
}

export function dispatchWhenMounted(node: CrInstance, type: string, init: Record<string, unknown>): void {
  queueMicrotask(() => {
    if (isMounted(node)) dispatchSynthetic(node, type, init, false);
  });
}
