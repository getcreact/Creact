import candidates from "./candidates.ts";
import {ruleInstant} from "./rule-instant.ts";
import type {Rule, RuleTransition, Transition} from "./types.ts";

function togglesBetween(transitions: readonly Transition[], std: number, dst: number): boolean {
  return transitions.every((t) => Math.min(t.before, t.after) === std && Math.max(t.before, t.after) === dst);
}

function yearOf(at: number): number {
  return new Date(at).getUTCFullYear();
}

function ruleMatchingAll(transitions: readonly Transition[], before: number): RuleTransition | undefined {
  const first = transitions[0];
  if (first === undefined) return undefined;

  return candidates(first.at, before).find((candidate) => transitions.every((t) => ruleInstant(yearOf(t.at), candidate, before) === t.at));
}

export function fitRule(transitions: readonly Transition[]): Rule | null {
  const first = transitions[0];
  if (first === undefined || transitions.length % 2 !== 0) return null;
  const std = Math.min(first.before, first.after);
  const dst = Math.max(first.before, first.after);
  if (!togglesBetween(transitions, std, dst)) return null;
  const toDst = ruleMatchingAll(
    transitions.filter((t) => t.after === dst),
    std,
  );
  const toStd = ruleMatchingAll(
    transitions.filter((t) => t.after === std),
    dst,
  );
  if (!toDst || !toStd) return null;

  return {std, dst, toDst, toStd};
}

export function ruleTransitions(rule: Rule, fromYear: number, toYear: number): Transition[] {
  const transitions: Transition[] = [];
  for (let year = fromYear; year <= toYear; year++) {
    transitions.push({at: ruleInstant(year, rule.toDst, rule.std), before: rule.std, after: rule.dst});
    transitions.push({at: ruleInstant(year, rule.toStd, rule.dst), before: rule.dst, after: rule.std});
  }

  return transitions.sort((a, b) => a.at - b.at);
}

export function sameTransitions(a: readonly Transition[], b: readonly Transition[]): boolean {
  return a.length === b.length && a.every((t, i) => t.at === b[i]?.at && t.after === b[i]?.after);
}

export function ruleOffsetAt(rule: Rule, at: number): number {
  const year = yearOf(at);
  const toDst = ruleInstant(year, rule.toDst, rule.std);
  const toStd = ruleInstant(year, rule.toStd, rule.dst);
  const daylight = toDst < toStd ? at >= toDst && at < toStd : at < toStd || at >= toDst;

  return daylight ? rule.dst : rule.std;
}
