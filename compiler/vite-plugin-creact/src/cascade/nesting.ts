import type {Selector} from "lightningcss";

import {asObject} from "../values/lcss.js";
import type {CrVariantPseudo} from "../types.js";
import {selectorTargets} from "./selector.js";
import type {CrMatchedTarget, CrNestedSelector} from "./types.js";

export function unnested(selectors: readonly Selector[]): CrNestedSelector[] {
  return selectors.map((selector) => ({selector, boost: 0}));
}

type CrSelectorPart = Selector[number];

interface CrExpansion {
  readonly selector: Selector;
  readonly picks: readonly number[];
}

const NESTED_LIST_FIELDS = ["selectors", "of"] as const;

function isNestingPart(part: unknown): boolean {
  return asObject(part)?.type === "nesting";
}

function ownSpecificity(selector: Selector, pseudos: ReadonlySet<CrVariantPseudo>): number {
  const matched = selectorTargets(selector, pseudos).map((target) => (target.kind === "drop" ? 0 : target.specificity));

  return Math.max(0, ...matched);
}

function substituteInList(list: readonly Selector[], parents: readonly Selector[]): Selector[] {
  return list.flatMap((selector) => expansions(selector, parents).map((expansion) => expansion.selector));
}

function substituteInPart(part: CrSelectorPart, parents: readonly Selector[]): CrSelectorPart {
  const node = asObject(part);
  if (node?.type !== "pseudo-class") return part;

  let out = node;
  for (const field of NESTED_LIST_FIELDS) {
    const list = node[field];
    if (Array.isArray(list)) out = {...out, [field]: substituteInList(list, parents)};
  }

  return out as CrSelectorPart;
}

function expansions(selector: Selector, parents: readonly Selector[]): CrExpansion[] {
  let out: CrExpansion[] = [{selector: [], picks: []}];
  for (const part of selector) {
    if (isNestingPart(part)) {
      out = out.flatMap((expansion) =>
        parents.map((parent, index) => ({
          selector: [...expansion.selector, ...parent],
          picks: [...expansion.picks, index],
        })),
      );
    } else {
      const substituted = substituteInPart(part, parents);
      out = out.map((expansion) => ({selector: [...expansion.selector, substituted], picks: expansion.picks}));
    }
  }

  return out;
}

function parentBoosts(parents: readonly CrNestedSelector[], pseudos: ReadonlySet<CrVariantPseudo>): number[] {
  const ranked = parents.map((parent) => ({parent, specificity: ownSpecificity(parent.selector, pseudos) + parent.boost}));
  const highest = Math.max(0, ...ranked.map(({specificity}) => specificity));

  return ranked.map(({parent, specificity}) => highest - specificity + parent.boost);
}

export function resolveNesting(parents: readonly CrNestedSelector[], selectors: readonly Selector[], pseudos: ReadonlySet<CrVariantPseudo>): CrNestedSelector[] {
  const boosts = parentBoosts(parents, pseudos);
  const parentSelectors = parents.map((parent) => parent.selector);

  return selectors.flatMap((selector) =>
    expansions(selector, parentSelectors).map(({selector: expanded, picks}) => ({
      selector: expanded,
      boost: picks.reduce((sum, pick) => sum + (boosts[pick] ?? 0), 0),
    })),
  );
}

export function boostedTarget(target: CrMatchedTarget, boost: number): CrMatchedTarget {
  if (boost === 0 || target.kind === "universal") return target;

  return {...target, specificity: target.specificity + boost};
}
