import {type CrWireEvent, type CrWireFields, Modifier} from "./event-types.js";

export function numberField(value: unknown, fallback: number): number {
  return typeof value === "number" ? value : fallback;
}

export function stringField(value: unknown, fallback: string): string {
  return typeof value === "string" ? value : fallback;
}

export function parseWireEvent(json: string): CrWireEvent | null {
  try {
    const event = JSON.parse(json) as Partial<CrWireEvent> | null;

    return typeof event?.type === "string" && event.type.length > 0 ? (event as CrWireEvent) : null;
  } catch {
    return null;
  }
}

function flagged(wire: CrWireFields, short: string, long: string): boolean {
  return wire[short] === true || wire[long] === true;
}

export function modifierBits(wire: CrWireFields): number {
  if (typeof wire.mods === "number") return wire.mods;

  return (
    (flagged(wire, "shift", "shiftKey") ? Modifier.Shift : 0) |
    (flagged(wire, "ctrl", "ctrlKey") ? Modifier.Control : 0) |
    (flagged(wire, "alt", "altKey") ? Modifier.Alt : 0) |
    (flagged(wire, "meta", "metaKey") ? Modifier.Meta : 0)
  );
}

export function hasCommandModifier(wire: CrWireFields): boolean {
  return (modifierBits(wire) & (Modifier.Control | Modifier.Meta)) !== 0;
}
