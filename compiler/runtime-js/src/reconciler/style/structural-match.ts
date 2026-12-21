import {NO_NODES, propsOf, selfOf} from "./match-subject.js";
import {elementSiblings, positionAmongSiblings} from "./sibling-positions.js";
import type {CrConditionTest, CrContextCondition, CrMatchNode, CrMatchSubject, CrNthTest, CrPseudoTest} from "./types.js";

function hasText(value: unknown): boolean {
  if (typeof value === "string") return value.length > 0;

  if (typeof value === "number" || typeof value === "bigint") return true;

  return Array.isArray(value) && value.some(hasText);
}

function isBlankText(n: CrMatchNode): boolean {
  return n.kind === "text" && !hasText(n.rawProps?.children);
}

function isEmpty(n: CrMatchNode): boolean {
  return (n.children ?? NO_NODES).every(isBlankText) && !hasText(propsOf(n).children);
}

function isFirstFromSide(n: CrMatchSubject, ofType: boolean, fromEnd: boolean): boolean {
  const siblings = n.parent?.children ?? NO_NODES;

  return positionAmongSiblings(selfOf(n), siblings, ofType, fromEnd) === 1;
}

function siblingFromSide(siblings: readonly CrMatchNode[], step: number, fromEnd: boolean): CrMatchNode | undefined {
  return siblings[fromEnd ? siblings.length - 1 - step : step];
}

function highestMatchingPosition(a: number, b: number): number {
  return a > 0 ? Number.POSITIVE_INFINITY : b;
}

function matchesAny(of: readonly CrContextCondition[], n: CrMatchSubject, matches: CrConditionTest): boolean {
  for (const sel of of) if (matches(sel, n)) return true;

  return false;
}

function positionAmongMatching(test: CrNthTest, n: CrMatchSubject, of: readonly CrContextCondition[], matches: CrConditionTest): number {
  const self = selfOf(n);
  if (!matchesAny(of, n, matches)) return 0;

  const siblings = elementSiblings(n.parent?.children ?? NO_NODES);
  const fromEnd = test.nth.startsWith("last");
  const limit = highestMatchingPosition(test.a, test.b);
  let position = 1;
  for (let step = 0; step < siblings.length && position <= limit; step++) {
    const sibling = siblingFromSide(siblings, step, fromEnd);
    if (sibling === self) return position;

    if (sibling !== undefined && matchesAny(of, sibling, matches)) position++;
  }

  return 0;
}

function nthPosition(test: CrNthTest, n: CrMatchSubject, matches: CrConditionTest): number {
  const siblings = n.parent?.children;
  if (!siblings) return 0;

  if (test.of) return positionAmongMatching(test, n, test.of, matches);

  const ofType = test.nth.endsWith("of-type");

  return positionAmongSiblings(selfOf(n), siblings, ofType, test.nth.startsWith("last"));
}

function nthMatches(a: number, b: number, position: number): boolean {
  if (a === 0) return position === b;

  const steps = (position - b) / a;

  return Number.isInteger(steps) && steps >= 0;
}

export default function structuralMatches(test: CrPseudoTest, n: CrMatchSubject, matches: CrConditionTest): boolean {
  if (typeof test !== "string") {
    const position = nthPosition(test, n, matches);

    return position > 0 && nthMatches(test.a, test.b, position);
  }

  if (test === "empty") return isEmpty(n);

  const ofType = test.endsWith("-of-type");
  if (test.startsWith("last")) return isFirstFromSide(n, ofType, true);

  if (test.startsWith("only")) {
    return isFirstFromSide(n, ofType, false) && isFirstFromSide(n, ofType, true);
  }

  return isFirstFromSide(n, ofType, false);
}
