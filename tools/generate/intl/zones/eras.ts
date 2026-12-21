import candidates from "./candidates.ts";
import {firstMismatch} from "./era-check.ts";
import {ruleOffsetAt, ruleTransitions} from "./rules.ts";
import type {Era, Rule, Transition} from "./types.ts";

interface RuleCover {
  readonly rule: Rule | null;
  readonly end: number;
}

const MIN_RULE_TRANSITIONS = 4;

function yearOf(at: number): number {
  return new Date(at).getUTCFullYear();
}

function* ruleTransitionsBetween(rule: Rule, from: number, until: number): Generator<Transition> {
  for (let year = yearOf(from) - 1; year <= yearOf(until) + 1; year++) {
    for (const t of ruleTransitions(rule, year, year)) if (t.at > from) yield t;
  }
}

function sameTransition(a: Transition | undefined, b: Transition | undefined): boolean {
  return a !== undefined && b !== undefined && a.at === b.at && a.before === b.before && a.after === b.after;
}

function ruleCoverEnd(rule: Rule, from: number, transitions: readonly Transition[], start: number, until: number): number {
  let covered = start;
  for (const ruleTransition of ruleTransitionsBetween(rule, from, until)) {
    const next = transitions[covered];
    if (next !== undefined && sameTransition(ruleTransition, next)) covered++;
    else return ruleTransition.at >= (next?.at ?? until) ? covered : covered - 1;
  }

  return covered;
}

function pairRules(a: Transition, b: Transition): Rule[] {
  const std = Math.min(a.before, a.after);
  const dst = Math.max(a.before, a.after);
  const [toDst, toStd] = a.after === dst ? [a, b] : [b, a];

  return candidates(toDst.at, std).flatMap((d) => candidates(toStd.at, dst).map((s) => ({std, dst, toDst: d, toStd: s})));
}

function candidateRules(transitions: readonly Transition[], start: number): Rule[] {
  const a = transitions[start];
  const b = transitions[start + 1];
  if (!a || !b || a.before === a.after || b.after !== a.before) return [];

  return pairRules(a, b);
}

function longestRule(transitions: readonly Transition[], start: number, from: number, state: number, until: number): RuleCover {
  const fits = candidateRules(transitions, start)
    .filter((rule) => ruleOffsetAt(rule, from) === state)
    .map((rule) => ({rule, end: ruleCoverEnd(rule, from, transitions, start, until)}))
    .filter(({end}) => end - start >= MIN_RULE_TRANSITIONS)
    .sort((a, b) => b.end - a.end);
  const holds = ({rule, end}: {rule: Rule; end: number}): boolean => firstMismatch({from, offset: rule.std, rule}, transitions[end]?.at ?? until, transitions, state) === null;

  return fits.find(holds) ?? {rule: null, end: start};
}

function isDaylightBump(before: number | undefined, offset: number, after: number): boolean {
  return before !== undefined && offset > before && offset > after;
}

export function fitEras(transitions: readonly Transition[], first: number, from: number, until: number, afterUntil: number): Era[] {
  const eras: Era[] = [];
  let state = first;
  let start = from;
  let index = 0;
  for (;;) {
    const {rule, end} = longestRule(transitions, index, start, state, until);
    const endTransition = transitions[end];
    const next = endTransition ? endTransition.after : afterUntil;
    eras.push(rule ? {from: start, offset: rule.std, rule} : {from: start, offset: state, daylight: isDaylightBump(transitions[index - 1]?.before, state, next)});
    if (!endTransition) return eras;
    start = endTransition.at;
    state = endTransition.after;
    index = end + 1;
  }
}

export function currentEraStart(actual: readonly Transition[], current: readonly Transition[]): number {
  let i = actual.length;
  let j = current.length;
  while (i > 0 && j > 0 && sameTransition(actual[i - 1], current[j - 1])) {
    i--;
    j--;
  }

  return Math.max(actual[i - 1]?.at ?? -Infinity, current[j - 1]?.at ?? -Infinity);
}
