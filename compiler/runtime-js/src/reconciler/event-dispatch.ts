import {dispatchWindowListeners} from "../globals/event-listeners.js";
import {WindowPhase} from "../globals/types.js";
import {restoreControlledValue} from "./controlled.js";
import {reactParentOf} from "./elements/element-tree.js";
import {runDefaultActions} from "./elements/default-actions.js";
import type {CrLocalBoxes, CrPhaseRun} from "./event-dispatch-types.js";
import {followUpAllowed} from "./event-follow-ups.js";
import {type CrEventSpec, eventSpecFor} from "./event-specs.js";
import {installHandlerInterest} from "./handler-interest.js";
import {setEventDispatch} from "./input-router.js";
import {isDefaultPrevented} from "./input-verdict.js";
import {InputVerdict} from "./event-types.js";
import type {CrInstance} from "./instance-types.js";
import {localBoxes} from "./local-boxes.js";
import {nodeForHandle} from "./node-registry.js";
import {runNode, verdictOf} from "./phase-run.js";
import {forgetPointers, trackMovement} from "./pointer-tracking.js";
import {routeAtTarget} from "./target-routing.js";
import {type CrSyntheticEvent, createSyntheticEvent} from "./synthetic-event.js";
import {type CrWireEvent, EventPhase} from "./event-types.js";
import {domFieldsFromWire} from "./dom-event-fields.js";

interface CrPropagation {
  readonly wire: CrWireEvent;
  readonly handle: number;
  readonly path: readonly CrInstance[];
  readonly fields: Record<string, unknown>;
  readonly boxes: CrLocalBoxes | null;
  readonly toWindow: boolean;
}

function propagationPath(targetHandle: number): CrInstance[] {
  const path: CrInstance[] = [];
  for (let node = nodeForHandle(targetHandle) ?? null; node; node = reactParentOf(node)) path.push(node);

  return path;
}

function phaseAt(index: number, away: number): number {
  return index === 0 ? EventPhase.AtTarget : away;
}

function propagate({path, boxes, toWindow}: CrPropagation, spec: CrEventSpec, event: CrSyntheticEvent): void {
  if (toWindow && spec.windowType) {
    event.eventPhase = EventPhase.Capturing;
    dispatchWindowListeners(spec.windowType, event, WindowPhase.Capture);
  }

  const capture: CrPhaseRun = {spec, event, boxes, props: spec.captureProps};
  for (let index = path.length - 1; index >= 0 && !event.isPropagationStopped(); index--) {
    const node = path[index];
    if (node) runNode(node, phaseAt(index, EventPhase.Capturing), capture);
  }

  const bubble: CrPhaseRun = {spec, event, boxes, props: spec.handlerProps};
  const last = spec.bubbles ? path.length : Math.min(1, path.length);
  for (let index = 0; index < last && !event.isPropagationStopped(); index++) {
    const node = path[index];
    if (node) runNode(node, phaseAt(index, EventPhase.Bubbling), bubble);
  }

  if (toWindow && spec.bubbles && spec.windowType && !event.isPropagationStopped()) {
    event.eventPhase = EventPhase.Bubbling;
    dispatchWindowListeners(spec.windowType, event, WindowPhase.Bubble);
  }

  event.currentTarget = null;
  event.eventPhase = EventPhase.None;
}

function dispatchAlongPath(propagation: CrPropagation, wireType: string): number {
  const spec = eventSpecFor(wireType);
  if (!spec) return 0;

  const {wire, handle, fields} = propagation;
  const event = createSyntheticEvent(spec, wire, handle, fields);
  propagate(propagation, spec, event);

  return verdictOf(event);
}

function propagationFor(handle: number, wire: CrWireEvent): CrPropagation {
  const fields = domFieldsFromWire(wire);
  trackMovement(wire, fields);

  return {
    wire,
    handle,
    path: propagationPath(handle),
    fields,
    boxes: localBoxes(wire),
    toWindow: wire.echo !== true,
  };
}

function dispatchWithLeadInsAndFollowUps(propagation: CrPropagation, spec: CrEventSpec): number {
  const {wire} = propagation;
  let verdict = 0;
  for (const lead of spec.leadIns ?? []) verdict |= dispatchAlongPath(propagation, lead);
  verdict |= dispatchAlongPath(propagation, wire.type);
  for (const follow of spec.followUps ?? []) {
    if (followUpAllowed(follow, wire, isDefaultPrevented(verdict))) verdict |= dispatchAlongPath(propagation, follow);
  }

  return verdict;
}

function defaultActionsPrevented({wire, path, fields}: CrPropagation, prevented: boolean): boolean {
  if (path.length === 0) return false;

  const routed = Object.assign(Object.create(null) as Record<string, unknown>, fields, {
    type: wire.type,
    defaultPrevented: prevented,
  }) as CrWireEvent;

  return runDefaultActions(path, routed, prevented);
}

function routePropagating(handle: number, wire: CrWireEvent, spec: CrEventSpec): number {
  const propagation = propagationFor(handle, wire);
  let verdict = dispatchWithLeadInsAndFollowUps(propagation, spec);

  if (wire.type === "change") restoreControlledValue(handle, wire);

  if (defaultActionsPrevented(propagation, isDefaultPrevented(verdict))) verdict |= InputVerdict.DefaultPrevented;

  return verdict;
}

function routeToHandlers(handle: number, wire: CrWireEvent, hostPath: readonly number[] | null): number {
  const spec = hostPath ? eventSpecFor(wire.type) : undefined;

  return spec ? routePropagating(handle, wire, spec) : routeAtTarget(handle, wire);
}

export function installEventDispatch(): void {
  setEventDispatch({route: routeToHandlers, reset: forgetPointers});
  installHandlerInterest();
}
