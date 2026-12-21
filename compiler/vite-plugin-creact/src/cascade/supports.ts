import type {SupportsCondition} from "lightningcss";

import {handlesCssWideKeyword} from "../emit/css-wide-keywords.js";
import {emitDeclaration} from "../emit/declaration.js";
import {probeStyleRules} from "../values/declaration-parser.js";
import type {CrEmitContext, CrUnitConverter, CrVariantPseudo} from "../types.js";
import {selectorTargets} from "./selector.js";
import {referencedVarNames} from "./var-definitions.js";
import type {CrProbedRule} from "../values/types.js";

function lastRule(css: string): CrProbedRule | null {
  return probeStyleRules(css)?.at(-1) ?? null;
}

function declarationSupported(property: string, value: string, converter: CrUnitConverter): boolean {
  if (property.startsWith("--")) return true;

  if (referencedVarNames(value).length > 0) return handlesCssWideKeyword(property);

  return declarationEmits(property, value, converter);
}

function declarationEmits(property: string, value: string, converter: CrUnitConverter): boolean {
  const declaration = lastRule(`.p{${property}:${value}}`)?.declarations[0];
  if (declaration == null) return false;

  let dropped = false;
  const context: CrEmitContext = {
    out: {},
    vars: new Map(),
    warn: () => {},
    drop: () => {
      dropped = true;
    },
    conv: converter,
    isRuntimeVar: () => false,
  };
  emitDeclaration(declaration, context);

  return !dropped && Object.keys(context.out).length > 0;
}

function selectorSupported(text: string, variantPseudos: ReadonlySet<CrVariantPseudo>): boolean {
  const selector = lastRule(`${text}{}`)?.selectors[0];

  const targets = selector == null ? [] : selectorTargets(selector, variantPseudos);

  return targets.length > 0 && targets.every((target) => target.kind === "class" || target.kind === "context");
}

interface CrSupportsEnv {
  readonly conv: CrUnitConverter;
  readonly variantPseudos: ReadonlySet<CrVariantPseudo>;
}

export function supportsConditionHolds(condition: SupportsCondition, env: CrSupportsEnv): boolean {
  switch (condition.type) {
    case "not":
      return !supportsConditionHolds(condition.value, env);
    case "and":
      return condition.value.every((part) => supportsConditionHolds(part, env));
    case "or":
      return condition.value.some((part) => supportsConditionHolds(part, env));
    case "declaration":
      return declarationSupported(String(condition.propertyId.property), condition.value, env.conv);
    case "selector":
      return selectorSupported(condition.value, env.variantPseudos);
    default:
      return false;
  }
}
