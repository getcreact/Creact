import {ruleOffsetAt, ruleTransitions} from "./rules.ts";
import {MINUTE} from "./time.ts";
import type {Era, Transition} from "./types.ts";

function yearOf(at: number): number {
  return new Date(at).getUTCFullYear();
}

function eraOffsetAt(era: Era, at: number): number {
  return "rule" in era ? ruleOffsetAt(era.rule, at) : era.offset;
}

function actualOffsetAt(transitions: readonly Transition[], before: number, at: number): number {
  return transitions.findLast((t) => t.at <= at)?.after ?? before;
}

function eraBreakpoints(era: Era, end: number): number[] {
  if (!("rule" in era)) return [era.from];

  return ruleTransitions(era.rule, yearOf(era.from) - 1, yearOf(end) + 1).map((t) => t.at);
}

export function firstMismatch(era: Era, end: number, transitions: readonly Transition[], before: number): number | null {
  const inside = (at: number): boolean => at >= era.from && at < end;
  const points = [...transitions.map((t) => t.at), ...eraBreakpoints(era, end)].filter(inside);
  for (const point of points.flatMap((at) => [at, at - MINUTE]).filter(inside)) {
    if (eraOffsetAt(era, point) !== actualOffsetAt(transitions, before, point)) return point;
  }

  return null;
}

export function verifyEras(zone: string, eras: readonly Era[], transitions: readonly Transition[], first: number, until: number): void {
  eras.forEach((era, i) => {
    const point = firstMismatch(era, eras[i + 1]?.from ?? until, transitions, first);
    if (point !== null) throw new Error(`gen-zones: ${zone} history is wrong at ${new Date(point).toISOString()}`);
  });
}
