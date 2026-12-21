import attrMatches from "./attr-match.js";
import {classSetOf} from "./class-list.js";
import {NO_TEST, nonEmpty} from "./context-conditions.js";
import {tagOf} from "./element-tag.js";
import stateMatches from "./element-states.js";
import {selfOf} from "./match-subject.js";
import {relativeMatches, someSibling} from "./relative-match.js";
import structuralMatches from "./structural-match.js";
import type {CrAncestorStep, CrCompoundTest, CrContextCondition, CrMatchNode, CrMatchSubject} from "./types.js";

const NO_CLASSES: readonly string[] = Object.freeze([]);

let matchScope: CrMatchNode | null = null;

export function matchWithScope<T>(scope: CrMatchNode | null, run: () => T): T {
  const outer = matchScope;
  matchScope = scope;
  try {
    return run();
  } finally {
    matchScope = outer;
  }
}

function isMatchScope(n: CrMatchSubject): boolean {
  return matchScope === null ? n.isRoot === true : selfOf(n) === matchScope;
}

function hasPositiveConditions(test: CrCompoundTest, classes: readonly string[]): boolean {
  return (
    classes.length > 0 ||
    test.scope === true ||
    test.tag !== undefined ||
    test.state !== undefined ||
    nonEmpty(test.states) ||
    nonEmpty(test.attrs) ||
    nonEmpty(test.pseudo) ||
    nonEmpty(test.any) ||
    nonEmpty(test.has)
  );
}

function hasAllClasses(n: CrMatchNode, classes: readonly string[]): boolean {
  if (classes.length === 0) return true;

  const set = classSetOf(n.classKey);
  for (const cls of classes) if (!set.has(cls)) return false;

  return true;
}

function compoundMatches(test: CrCompoundTest, classes: readonly string[], n: CrMatchSubject): boolean {
  if (test.scope === true && !isMatchScope(n)) return false;

  if (n.isRoot === true) {
    return test.root === true || test.scope === true || !hasPositiveConditions(test, classes);
  }

  return (
    test.root !== true &&
    hasAllClasses(n, classes) &&
    (test.tag === undefined || tagOf(n) === test.tag) &&
    (test.state === undefined || stateMatches(n, test.state)) &&
    (!test.states || test.states.every((s) => stateMatches(n, s))) &&
    (!test.attrs || test.attrs.every((a) => attrMatches(a, n))) &&
    (!test.pseudo || test.pseudo.every((p) => structuralMatches(p, n, contextMatches))) &&
    !test.not?.some((sel) => contextMatches(sel, n)) &&
    (!test.any || test.any.every((list) => list.some((sel) => contextMatches(sel, n)))) &&
    (!test.has || test.has.every((h) => relativeMatches(h, n, contextMatches)))
  );
}

function stepMatchesAt(step: CrAncestorStep, steps: readonly CrAncestorStep[], at: number, n: CrMatchNode): boolean {
  return compoundMatches(step, step.classes, n) && stepsMatch(steps, at + 1, n);
}

function stepsMatch(steps: readonly CrAncestorStep[], at: number, from: CrMatchSubject): boolean {
  const step = steps[at];
  if (step === undefined) return true;

  if (step.rel !== undefined) {
    return someSibling(from, -1, step.rel === "next", (s) => stepMatchesAt(step, steps, at, s));
  }

  if (step.child) return from.parent !== null && stepMatchesAt(step, steps, at, from.parent);

  for (let n = from.parent; n; n = n.parent) if (stepMatchesAt(step, steps, at, n)) return true;

  return false;
}

export function contextMatches(sel: CrContextCondition, n: CrMatchSubject): boolean {
  if (!compoundMatches(sel.is ?? NO_TEST, sel.self ?? NO_CLASSES, n)) return false;

  return !sel.up || stepsMatch(sel.up, 0, n);
}
