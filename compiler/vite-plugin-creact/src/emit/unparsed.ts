import type {Declaration, TokenOrValue} from "lightningcss";

import {EFFECT_PROPS, KNOWN_PROPS, kebabToCamel} from "./prop-tables.js";
import {parseDeclaration} from "../values/declaration-parser.js";
import {PROPERTY_DROP_CATEGORY} from "./drop-tables.js";
import {EFFECT_NONE, unparsedPaintReason} from "./effects.js";
import {emitEffectWithRuntimeVars} from "./runtime-vars.js";
import {emitUnparsedTiming} from "./timing.js";
import {emitUnparsedFont} from "./font.js";
import {hasPerspectiveNone, withoutPerspectiveNone} from "../values/perspective-none.js";
import {stringifyTokenList} from "../values/tokens.js";
import {containsVarCall, expandedDeclarationText} from "../values/var-expansion.js";
import type {CrEmitContext} from "../types.js";

type CrUnparsedDeclaration = Extract<Declaration, {property: "unparsed"}>;

function emitRuntimeVarValue(context: CrEmitContext, property: string, text: string): void {
  const camel = kebabToCamel(property);
  if (!KNOWN_PROPS.has(camel)) {
    context.drop("unresolved-var", `${property}: runtime variables are not supported here`);

    return;
  }

  context.out[camel] = text;
}

function reparse(context: CrEmitContext, property: string, text: string): Declaration | null {
  const declaration = parseDeclaration(property, text);
  if (declaration == null) return dropUnparsed(context, property, text);

  if (declaration.property !== "unparsed") return declaration;

  const tokens = declaration.value.value;
  if (emitFromTokens(context, property, tokens)) return null;

  return transformWithoutPerspectiveNone(property, tokens) ?? dropUnparsed(context, property, text);
}

function emitFromTokens(context: CrEmitContext, property: string, tokens: readonly TokenOrValue[]): boolean {
  return emitUnparsedTiming(context, property, tokens) || emitUnparsedFont(context, property, tokens);
}

function parsedDeclaration(property: string, text: string): Declaration | null {
  const declaration = parseDeclaration(property, text);

  return declaration == null || declaration.property === "unparsed" ? null : declaration;
}

function transformWithoutPerspectiveNone(property: string, tokens: readonly TokenOrValue[]): Declaration | null {
  if (property !== "transform" || !hasPerspectiveNone(tokens)) return null;

  const kept = withoutPerspectiveNone(tokens);
  const text = kept.length === 0 ? EFFECT_NONE : stringifyTokenList(kept);

  return text == null ? null : parsedDeclaration(property, text);
}

function dropUnparsed(context: CrEmitContext, property: string, text: string): null {
  const reason = unparsedPaintReason(property, text) ?? text;
  context.drop(PROPERTY_DROP_CATEGORY[property] ?? "unsupported-value", `${property}: ${reason}`);

  return null;
}

export function resolveUnparsedDeclaration(declaration: CrUnparsedDeclaration, context: CrEmitContext): Declaration | null {
  const property: unknown = declaration.value?.propertyId?.property;
  const tokens = declaration.value?.value ?? [];
  if (typeof property !== "string") {
    context.drop("unsupported-prop", "declaration without a property name");

    return null;
  }

  if (EFFECT_PROPS.has(property) && emitEffectWithRuntimeVars(context, property, tokens)) return null;

  const text = expandedDeclarationText(tokens, context);
  if (text == null) {
    context.drop("unresolved-var", property);

    return null;
  }

  if (EFFECT_PROPS.has(property) && text === EFFECT_NONE) {
    context.out[kebabToCamel(property)] = EFFECT_NONE;

    return null;
  }

  if (containsVarCall(text)) {
    emitRuntimeVarValue(context, property, text);

    return null;
  }

  return reparse(context, property, legacyOverflowAlias(property, text));
}

const OVERFLOW_PROPERTIES: ReadonlySet<string> = new Set(["overflow", "overflow-x", "overflow-y"]);

function legacyOverflowAlias(property: string, text: string): string {
  return OVERFLOW_PROPERTIES.has(property) ? text.replace(/\boverlay\b/g, "auto") : text;
}
