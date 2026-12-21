import {isElement, NO_NODES, selfOf} from "./match-subject.js";
import {elementIndexOf, elementSiblings} from "./sibling-positions.js";
import type {CrConditionTest, CrContextCondition, CrMatchNode, CrMatchSubject, CrRelativeTest} from "./types.js";

export function someSibling(n: CrMatchSubject, direction: 1 | -1, nearestOnly: boolean, matches: (sibling: CrMatchNode) => boolean): boolean {
  const siblings = n.parent?.children;
  if (!siblings) return false;

  const at = elementIndexOf(selfOf(n), siblings);
  if (at < 0) return false;

  const elements = elementSiblings(siblings);
  for (let i = at + direction; i >= 0 && i < elements.length; i += direction) {
    const sibling = elements[i];
    if (sibling !== undefined && matches(sibling)) return true;

    if (nearestOnly) return false;
  }

  return false;
}

function descendantMatches(sel: CrContextCondition, n: CrMatchNode, matches: CrConditionTest): boolean {
  for (const child of n.children ?? NO_NODES) {
    if (!isElement(child)) continue;

    if (matches(sel, child) || descendantMatches(sel, child, matches)) return true;
  }

  return false;
}

function childMatches(sel: CrContextCondition, n: CrMatchNode, matches: CrConditionTest): boolean {
  for (const child of n.children ?? NO_NODES) if (isElement(child) && matches(sel, child)) return true;

  return false;
}

export function relativeMatches(test: CrRelativeTest, n: CrMatchSubject, matches: CrConditionTest): boolean {
  const {rel, sel} = test;
  if (rel === "desc") return descendantMatches(sel, selfOf(n), matches);

  if (rel === "child") return childMatches(sel, selfOf(n), matches);

  return someSibling(n, 1, rel === "next", (s) => matches(sel, s));
}
