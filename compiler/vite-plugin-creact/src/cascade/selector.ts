import type {Selector} from "lightningcss";

import type {CrVariantPseudo} from "../types.js";
import {hasConditions, isBareRoot, selectorContext} from "./selector-context.js";
import {CLASS_SPECIFICITY, isSelectorDrop, subjectOf, TYPE_SPECIFICITY} from "./selector-compound.js";
import {contextKey} from "./selector-key.js";
import {parseComplex, selectorNodes} from "./selector-parse.js";
import type {CrComplex, CrCompound, CrSelectorDrop, CrSelectorTarget} from "./types.js";
import type {CrNode} from "../values/types.js";
import {isVariantPseudo} from "../variant-pseudo.js";

export const ANY_TARGET = "*";

function dropTarget({drop, generated}: CrSelectorDrop, parts: readonly CrNode[]): CrSelectorTarget {
  return {
    kind: "drop",
    reason: drop,
    namesClass: parts.some((part) => part.type === "class"),
    ...(generated && {generated}),
  };
}

function globalTarget(part: CrNode): CrSelectorTarget | null {
  if (part.type === "universal") return {kind: "universal", specificity: 0};

  if (part.type === "pseudo-class" && (part.kind === "root" || part.kind === "host")) {
    return {kind: "inherited", scope: "root", specificity: CLASS_SPECIFICITY};
  }

  if (part.type === "type" && part.name === "html") {
    return {kind: "inherited", scope: "root", specificity: TYPE_SPECIFICITY};
  }

  if (part.type === "type" && part.name === "body") {
    return {kind: "inherited", scope: "body", specificity: TYPE_SPECIFICITY};
  }

  return null;
}

function variantState(states: readonly string[]): CrVariantPseudo | null {
  const [state, ...rest] = states;
  if (state === undefined || rest.length > 0) return null;

  return isVariantPseudo(state) ? state : null;
}

function plainClassCompound({compounds}: CrComplex): CrCompound | null {
  const [compound, ...rest] = compounds;
  if (compound === undefined || rest.length > 0) return null;

  const plain = compound.classes.length === 1 && !compound.root && !hasConditions(compound);

  return plain && (compound.states.length === 0 || variantState(compound.states) !== null) ? compound : null;
}

function rootProblem(complex: CrComplex): string | null {
  const lastIndex = complex.compounds.length - 1;
  for (const [index, compound] of complex.compounds.entries()) {
    if (!compound.root) continue;

    if (index === lastIndex) return "selector targets the root element";

    if (!isBareRoot(compound)) {
      return "creact's root element only matches as plain :root / html / body (no classes, attributes, states, :not() or :has())";
    }
  }

  return null;
}

function contextTarget(complex: CrComplex): CrSelectorTarget {
  const subject = subjectOf(complex);
  const [anchor = ANY_TARGET, ...self] = subject.classes;
  const state = variantState(subject.states);

  return {
    kind: "context",
    key: contextKey(complex),
    target: state ? `${anchor}:${state}` : anchor,
    when: selectorContext(complex, self, state ? [] : subject.states),
    specificity: complex.specificity,
    ...(subject.element && {element: subject.element}),
  };
}

function classTarget({classes: [className = ""], states: [state]}: CrCompound, specificity: number): CrSelectorTarget {
  return {
    kind: "class",
    key: state ? `${className}:${state}` : className,
    baseKey: state ? className : null,
    specificity,
  };
}

function complexTarget(complex: CrComplex, parts: readonly CrNode[]): CrSelectorTarget {
  if (complex.compounds.every(isBareRoot)) {
    const scope = complex.compounds.length > 1 ? "body" : "root";

    return {kind: "inherited", scope, specificity: complex.specificity};
  }

  const problem = rootProblem(complex);
  if (problem) return dropTarget({drop: problem}, parts);

  const plain = plainClassCompound(complex);

  return plain ? classTarget(plain, complex.specificity) : contextTarget(complex);
}

export function selectorTargets(selector: Selector, variantPseudos: ReadonlySet<CrVariantPseudo>): CrSelectorTarget[] {
  const parts = selectorNodes(selector);
  const [first] = parts;
  if (first === undefined) return [dropTarget({drop: "empty selector"}, parts)];

  const global = parts.length === 1 ? globalTarget(first) : null;
  if (global) return [global];

  const parsed = parseComplex(parts, variantPseudos);
  if (isSelectorDrop(parsed)) return [dropTarget(parsed, parts)];

  return parsed.map((complex) => complexTarget(complex, parts));
}
