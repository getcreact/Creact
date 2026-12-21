import type {CrPhaseRun} from "./event-dispatch-types.js";
import {priorityForEvent, runWithEventPriority} from "./event-priority.js";
import {eventTargetFor} from "./event-target.js";
import {inputVerdict} from "./input-verdict.js";
import type {CrEventHandler, CrInstance} from "./instance-types.js";
import {setLocalBox} from "./local-boxes.js";
import type {CrSyntheticEvent} from "./synthetic-event.js";

export function verdictOf(event: CrSyntheticEvent): number {
  return inputVerdict(event.isPropagationStopped(), event.defaultPrevented);
}

function invoke(handler: CrEventHandler, {spec, event}: CrPhaseRun): void {
  try {
    runWithEventPriority(priorityForEvent(spec.type), () => handler(event));
  } catch (error) {
    console.error(`creact: ${spec.prop} handler threw`, error);
  }
}

export function runNode(node: CrInstance, phase: number, run: CrPhaseRun): void {
  const handlers = node.handlers;
  if (!handlers || (run.spec.skipWhenDisabled && node.rawProps.disabled === true)) return;

  for (const prop of run.props) {
    const handler = handlers[prop];
    if (!handler) continue;

    if (run.event.isImmediatePropagationStopped()) return;

    run.event.currentTarget = eventTargetFor(node.hostHandle);
    run.event.eventPhase = phase;
    setLocalBox(run.event, run.boxes?.get(node.hostHandle));
    invoke(handler, run);
  }
}
