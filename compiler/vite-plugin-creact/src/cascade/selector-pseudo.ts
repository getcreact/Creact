import {CLASS_SPECIFICITY, edit, TYPE_SPECIFICITY, union, unionJson} from "./selector-compound.js";
import {addHas, addMatchesAny, addNot, addNth} from "./selector-functions.js";
import type {CrNthKind} from "./selector-match.js";
import type {CrComplex, CrParsed, CrPseudos} from "./types.js";
import type {CrNode} from "../values/types.js";
import {isVariantPseudo} from "../variant-pseudo.js";

const ELEMENT_STATES: ReadonlySet<string> = new Set([
  "focus-visible",
  "focus-within",
  "disabled",
  "enabled",
  "checked",
  "indeterminate",
  "read-only",
  "read-write",
  "required",
  "optional",
  "placeholder-shown",
  "link",
  "any-link",
  "open",
  "closed",
  "valid",
  "invalid",
  "user-valid",
  "user-invalid",
]);

const SIMPLE_STRUCTURAL: ReadonlySet<string> = new Set(["first-child", "last-child", "only-child", "first-of-type", "last-of-type", "only-of-type", "empty"]);

const NTH_KINDS: Readonly<Record<string, CrNthKind>> = {
  "nth-child": "child",
  "nth-last-child": "last-child",
  "nth-of-type": "of-type",
  "nth-last-of-type": "last-of-type",
};

const NEVER_MATCHING: ReadonlySet<string> = new Set(["visited", "target", "target-within", "local-link", "autofill", "fullscreen", "modal", "picture-in-picture", "playing", "paused"]);

const GENERATED_ELEMENTS: ReadonlySet<string> = new Set(["before", "after", "marker"]);

function addState(complex: CrComplex, state: string): CrParsed {
  return edit(complex, CLASS_SPECIFICITY, (compound) => ({...compound, states: union(compound.states, [state])}));
}

function isCustomPseudo(part: CrNode): boolean {
  return part.kind === "custom" || part.kind === "custom-function";
}

export function pseudoName(part: CrNode): string {
  if (isCustomPseudo(part) && typeof part.name === "string") return part.name.toLowerCase();

  return String(part.kind);
}

export function addPseudoClass(complex: CrComplex, part: CrNode, pseudos: CrPseudos): CrParsed {
  const kind = pseudoName(part);
  switch (kind) {
    case "is":
    case "any":
    case "matches":
    case "where":
      return addMatchesAny(complex, part.selectors, kind !== "where", pseudos);
    case "not":
      return addNot(complex, part, pseudos);
    case "has":
      return addHas(complex, part, pseudos);
    case "root":
    case "host":
      return edit(complex, CLASS_SPECIFICITY, (compound) => ({...compound, root: true}));
    case "defined":
    case "scope":
      return edit(complex, CLASS_SPECIFICITY, (compound) => compound);
  }

  if (isVariantPseudo(kind) && !pseudos.has(kind)) return {drop: `pseudo-class :${kind} not enabled`};

  if (isVariantPseudo(kind) || ELEMENT_STATES.has(kind)) return addState(complex, kind);

  if (SIMPLE_STRUCTURAL.has(kind)) {
    return edit(complex, CLASS_SPECIFICITY, (compound) => ({...compound, pseudo: unionJson(compound.pseudo, [kind])}));
  }

  const nth = NTH_KINDS[kind];
  if (nth) return addNth(complex, part, nth, pseudos);

  if (NEVER_MATCHING.has(kind)) return {drop: `pseudo-class :${kind} never matches in creact`};

  return {drop: `pseudo-class :${kind} not supported`};
}

export function addPseudoElement(complex: CrComplex, kind: string): CrParsed {
  if (kind === "placeholder" || kind === "selection") {
    return edit(complex, TYPE_SPECIFICITY, (compound) => ({...compound, element: kind}));
  }

  if (GENERATED_ELEMENTS.has(kind)) {
    return {
      drop: `::${kind} generated content is not supported (creact has no generated boxes; render a real element instead)`,
      generated: true,
    };
  }

  return {drop: `pseudo-element ::${kind} not supported`};
}
