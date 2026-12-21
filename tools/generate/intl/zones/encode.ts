import {intern} from "../codegen.ts";
import {MINUTE} from "./time.ts";
import type {Era, Rule, RuleTransition} from "./types.ts";

const QUARTER_HOUR = 15 * MINUTE;

export function b36(n: number): string {
  return n < 0 ? `-${(-n).toString(36)}` : n.toString(36);
}

export function encodeTransition(transition: RuleTransition): string {
  return [transition.m, transition.wd, transition.day, transition.time].map(b36).join(".");
}

export function ruleText(rule: Rule): string {
  return `${encodeTransition(rule.toDst)}/${encodeTransition(rule.toStd)}/${b36(rule.dst - rule.std)}`;
}

function eraSpec(era: Era, rules: string[]): string {
  if ("rule" in era) return `${b36(era.offset)}/${b36(intern(rules, ruleText(era.rule)))}`;

  return era.daylight ? `${b36(era.offset)}+` : b36(era.offset);
}

function encodeStep(ms: number): string {
  return ms % QUARTER_HOUR === 0 ? b36(ms / QUARTER_HOUR) : `~${b36(ms / MINUTE)}`;
}

export function encodeEras(eras: readonly Era[], until: number, rules: string[]): string {
  let previous = 0;
  const step = (at: number): string => {
    const delta = encodeStep(at - previous);
    previous = at;

    return delta;
  };
  const parts = eras.map((era, i) => (i === 0 ? eraSpec(era, rules) : `${step(era.from)}:${eraSpec(era, rules)}`));

  return [...parts, step(until)].join(" ");
}
