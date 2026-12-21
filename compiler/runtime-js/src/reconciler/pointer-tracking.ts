import type {CrWireEvent} from "./event-types.js";
import {numberField} from "./wire-event.js";

interface CrPointerPosition {
  x: number;
  y: number;
}

const POINTER_MOVEMENT: ReadonlySet<string> = new Set(["pointerDown", "pointerMove", "pointerUp"]);

const mouseSuppressed = new Set<number>();

const lastPointerPosition = new Map<number, CrPointerPosition>();

function pointerIdOf(wire: CrWireEvent): number {
  return numberField(wire.pointerId, 0);
}

export function trackMovement(wire: CrWireEvent, fields: Record<string, unknown>): void {
  const {x, y} = wire;
  if (wire.echo === true || !POINTER_MOVEMENT.has(wire.type)) return;

  if (typeof x !== "number" || typeof y !== "number") return;

  const id = pointerIdOf(wire);
  const last = lastPointerPosition.get(id) ?? {x, y};
  fields.movementX = x - last.x;
  fields.movementY = y - last.y;
  last.x = x;
  last.y = y;
  lastPointerPosition.set(id, last);
}

export function mouseFollowUpAllowed(wire: CrWireEvent, prevented: boolean): boolean {
  const id = pointerIdOf(wire);
  if (wire.type === "pointerDown") {
    if (prevented) mouseSuppressed.add(id);
    else mouseSuppressed.delete(id);
  }

  const suppressed = mouseSuppressed.has(id);
  if (wire.type === "pointerUp" || wire.type === "pointerCancel") mouseSuppressed.delete(id);

  return !suppressed;
}

export function forgetPointers(): void {
  mouseSuppressed.clear();
  lastPointerPosition.clear();
}
