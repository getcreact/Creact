import type {Declaration} from "lightningcss";

import type {CrVariantPseudo} from "../types.js";
import {boostedTarget} from "./nesting.js";
import {selectorTargets} from "./selector.js";
import type {CrMatchedTarget, CrNestedSelector, CrPseudoElement, CrSelectorTarget} from "./types.js";

interface CrMatchScope {
  readonly starting: boolean;
  readonly variantPseudos: ReadonlySet<CrVariantPseudo>;
}

type CrDroppedTarget = Extract<CrSelectorTarget, {kind: "drop"}>;

function pseudoElementOf(target: CrMatchedTarget): CrPseudoElement | undefined {
  return target.kind === "context" ? target.element : undefined;
}

function setsContent(declarations: readonly Declaration[]): boolean {
  return declarations.some((declaration) => declaration.property === "custom" && declaration.value.name === "content");
}

function setsOnlyVariables(declarations: readonly Declaration[]): boolean {
  return declarations.every((declaration) => declaration.property === "custom" && declaration.value.name.startsWith("--"));
}

function isSilentDrop(target: CrDroppedTarget, declarations: readonly Declaration[]): boolean {
  return setsOnlyVariables(declarations) || (target.generated === true && !setsContent(declarations));
}

function dropNote(target: CrDroppedTarget, declarations: readonly Declaration[]): string | null {
  return isSilentDrop(target, declarations) ? null : `selector dropped: ${target.reason}`;
}

function startingElementNote(element: CrPseudoElement): string {
  return `selector dropped: ::${element} has no entry transition, so @starting-style does not apply to it`;
}

export function matchedTargets(selectors: readonly CrNestedSelector[], declarations: readonly Declaration[], scope: CrMatchScope, note: (message: string) => void): CrMatchedTarget[] {
  const targets: CrMatchedTarget[] = [];
  for (const {selector, boost} of selectors) {
    for (const target of selectorTargets(selector, scope.variantPseudos)) {
      if (target.kind === "drop") {
        const message = dropNote(target, declarations);
        if (message) note(message);

        continue;
      }

      const element = pseudoElementOf(target);
      if (scope.starting && element) note(startingElementNote(element));
      else targets.push(boostedTarget(target, boost));
    }
  }

  return targets;
}
