import type {Declaration} from "lightningcss";

import {EFFECT_PROPS, KNOWN_PROPS, kebabToCamel} from "../emit/prop-tables.js";
import type {CrEmitContext} from "../types.js";
import {expandedDeclarationText} from "../values/var-expansion.js";
import {referencedVarNames} from "./var-definitions.js";
import type {CrIsDeferredVar} from "./types.js";

export const RUNTIME_SPLIT_SHORTHANDS: readonly string[] = [
  "background",
  "border",
  "borderBottom",
  "borderColor",
  "borderLeft",
  "borderRight",
  "borderTop",
  "borderWidth",
  "flex",
  "flexFlow",
  "gap",
  "inset",
  "margin",
  "outline",
  "overflow",
  "padding",
  "placeContent",
  "placeItems",
  "placeSelf",
];

function deferrableKey(property: string): string | null {
  const camel = kebabToCamel(property);
  const known = KNOWN_PROPS.has(camel) || EFFECT_PROPS.has(property) || RUNTIME_SPLIT_SHORTHANDS.includes(camel);

  return known ? camel : null;
}

function referencesElementVar(text: string, isRuntimeVar: CrIsDeferredVar): boolean {
  return referencedVarNames(text).some((name) => !isRuntimeVar(name));
}

export function emitDeferredDeclaration(decl: Declaration, context: CrEmitContext, isRuntimeVar: CrIsDeferredVar): boolean {
  if (decl.property !== "unparsed") return false;

  const text = expandedDeclarationText(decl.value.value, context);
  if (text == null || !referencesElementVar(text, isRuntimeVar)) return false;

  const property = String(decl.value.propertyId.property);
  const key = deferrableKey(property);
  if (key) context.out[key] = text;
  else context.drop("unresolved-var", `${property}: element variables are not supported here`);

  return true;
}
