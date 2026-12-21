import {mouseFollowUpAllowed} from "./pointer-tracking.js";
import type {CrWireEvent} from "./event-types.js";
import {hasCommandModifier, stringField} from "./wire-event.js";

function keyPressFollows(wire: CrWireEvent, prevented: boolean): boolean {
  if (prevented || hasCommandModifier(wire)) return false;

  const key = stringField(wire.key, "");

  return key === "Enter" || key.length === 1;
}

export function isMouseFollowUp(follow: string): boolean {
  return follow.startsWith("mouse");
}

export function followUpAllowed(follow: string, wire: CrWireEvent, prevented: boolean): boolean {
  if (follow === "keyPress") return keyPressFollows(wire, prevented);

  return !isMouseFollowUp(follow) || mouseFollowUpAllowed(wire, prevented);
}
