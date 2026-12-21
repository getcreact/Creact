import type {TokenOrValue} from "lightningcss";

import {parseDeclaration} from "../values/declaration-parser.js";
import {expandedDeclarationText, findVarCall} from "../values/var-expansion.js";
import type {CrEmitContext} from "../types.js";
import {PROPERTY_DROP_CATEGORY} from "./drop-tables.js";
import {emitEffect} from "./effects.js";
import {kebabToCamel} from "./prop-tables.js";

const MAX_RUNTIME_VAR_SLOTS = 8;

const VAR_CALL_OPEN = "var(";

const DEFAULT_DROP_REASON = "runtime variables are only supported as the color";

interface CrMaskedText {
  readonly text: string;
  readonly calls: readonly string[];
}

interface CrMaskedEmission {
  readonly produced: string | null;
  readonly dropReason: string;
}

function runtimeVarSentinel(index: number): string {
  return `#000000${(index + 1).toString(16).padStart(2, "0")}`;
}

function varCallEnd(text: string, start: number): number | null {
  let depth = 1;
  let index = start + VAR_CALL_OPEN.length;
  while (index < text.length && depth > 0) {
    if (text[index] === "(") depth++;
    else if (text[index] === ")") depth--;

    index++;
  }

  return depth === 0 ? index : null;
}

function maskVarCalls(text: string): CrMaskedText | null {
  const calls: string[] = [];
  let out = "";
  let from = 0;
  for (let start = findVarCall(text, from); start >= 0; start = findVarCall(text, from)) {
    const end = varCallEnd(text, start);
    if (end == null || calls.length >= MAX_RUNTIME_VAR_SLOTS) return null;

    out += text.slice(from, start) + runtimeVarSentinel(calls.length);
    calls.push(text.slice(start, end));
    from = end;
  }

  return {text: out + text.slice(from), calls};
}

function unmaskVarCalls(text: string, calls: readonly string[]): string {
  return calls.reduce((out, call, index) => out.split(runtimeVarSentinel(index)).join(call), text);
}

function emitMaskedEffect(context: CrEmitContext, property: string, masked: string): CrMaskedEmission {
  let dropReason = DEFAULT_DROP_REASON;
  const isolatedContext: CrEmitContext = {
    ...context,
    out: {},
    drop: (_category, detail) => {
      dropReason = detail;
    },
  };
  const declaration = parseDeclaration(property, masked);
  if (declaration != null && declaration.property === property) emitEffect(isolatedContext, property, declaration.value);

  const produced = isolatedContext.out[kebabToCamel(property)];

  return {produced: typeof produced === "string" ? produced : null, dropReason};
}

export function emitEffectWithRuntimeVars(context: CrEmitContext, property: string, tokens: readonly TokenOrValue[]): boolean {
  const text = expandedDeclarationText(tokens, context);
  if (text == null) return false;

  const masked = maskVarCalls(text);
  if (masked == null) return false;

  const {produced, dropReason} = emitMaskedEffect(context, property, masked.text);
  if (produced != null) {
    context.out[kebabToCamel(property)] = unmaskVarCalls(produced, masked.calls);

    return true;
  }

  if (masked.calls.length === 0) return false;

  context.warn(`${property}: dropped a declaration using a runtime variable (${dropReason})`);
  context.drop(PROPERTY_DROP_CATEGORY[property] ?? "unsupported-value", property);

  return true;
}
