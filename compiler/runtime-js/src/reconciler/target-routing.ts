import {dispatchWindowListeners} from "../globals/event-listeners.js";
import {restoreControlledValue} from "./controlled.js";
import {afterElementHandlers} from "./elements/default-actions.js";
import {isMouseFollowUp} from "./event-follow-ups.js";
import {type CrEventSpec, eventSpecFor, handlerPropFor, makeEventSpec} from "./event-specs.js";
import {isStopped} from "./input-verdict.js";
import {InputVerdict} from "./event-types.js";
import type {CrInstance} from "./instance-types.js";
import {nodeForHandle} from "./node-registry.js";
import {runNode, verdictOf} from "./phase-run.js";
import {type CrWireEvent, EventPhase} from "./event-types.js";
import {createSyntheticEvent} from "./synthetic-event.js";

function adHocSpec(type: string): CrEventSpec {
  return makeEventSpec(type, handlerPropFor(type), {bubbles: false, cancelable: true, windowType: null}, {});
}

function dispatchAtTarget(node: CrInstance, spec: CrEventSpec, wire: CrWireEvent): number {
  const event = createSyntheticEvent(spec, wire, node.hostHandle);
  runNode(node, EventPhase.AtTarget, {spec, event, boxes: null, props: spec.handlerProps});

  return verdictOf(event);
}

function dispatchToWindow(spec: CrEventSpec, wire: CrWireEvent, handle: number): number {
  if (!spec.bubbles || !spec.windowType) return 0;

  const event = createSyntheticEvent(spec, wire, handle);
  dispatchWindowListeners(spec.windowType, event);

  return event.defaultPrevented ? InputVerdict.DefaultPrevented : 0;
}

export function routeAtTarget(handle: number, wire: CrWireEvent): number {
  const spec = eventSpecFor(wire.type);
  const node = nodeForHandle(handle);
  let verdict = 0;
  if (node) {
    const targetSpec = spec ?? adHocSpec(wire.type);
    verdict = dispatchAtTarget(node, targetSpec, wire);
    for (const follow of targetSpec.followUps ?? []) {
      const followSpec = eventSpecFor(follow);
      if (followSpec && isMouseFollowUp(follow)) verdict |= dispatchAtTarget(node, followSpec, wire);
    }
  }

  if (wire.type === "change") restoreControlledValue(handle, wire);

  if (spec && wire.type.startsWith("key") && !isStopped(verdict)) verdict |= dispatchToWindow(spec, wire, handle);

  return afterElementHandlers(handle, wire, verdict, (nextHandle, nextEvent) => routeAtTarget(nextHandle, nextEvent as CrWireEvent));
}
