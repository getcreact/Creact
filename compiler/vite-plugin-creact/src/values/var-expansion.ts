import type {TokenOrValue} from "lightningcss";

import type {CrEmitContext, CrVarTable} from "../types.js";
import {parseColorText} from "./declaration-parser.js";
import {asArray, asObject} from "./lcss.js";
import {stringifyTokenList, trimWhitespaceTokens, varFallback, varIdent} from "./tokens.js";

type CrIsRuntimeVar = (name: string) => boolean;

const NEVER_RUNTIME: CrIsRuntimeVar = () => false;

function withNestedTokens(token: unknown, expand: (nested: readonly unknown[]) => unknown[] | null): unknown | null {
  const node = asObject(token);
  const inner = asObject(node?.value);
  if (node == null || inner == null) return token;

  if (node.type === "function") {
    const args = expand(asArray(inner.arguments) ?? []);

    return args == null ? null : {...node, value: {...inner, arguments: args}};
  }

  if (node.type === "unresolved-color" && asArray(inner.alpha)) {
    const alpha = expand(asArray(inner.alpha) ?? []);

    return alpha == null ? null : {...node, value: {...inner, alpha}};
  }

  return token;
}

export function expandVars(tokens: readonly unknown[], vars: CrVarTable, seen: ReadonlySet<string>, isRuntimeVar: CrIsRuntimeVar): unknown[] | null {
  const expandNested = (nested: readonly unknown[]): unknown[] | null => expandVars(nested, vars, seen, isRuntimeVar);
  const expanded: unknown[] = [];

  for (const token of tokens) {
    const ident = varIdent(token);
    if (ident == null) {
      const nested = withNestedTokens(token, expandNested);
      if (nested == null) return null;

      expanded.push(nested);
      continue;
    }

    const replacement = expandVarCall(token, ident, vars, seen, isRuntimeVar);
    if (replacement == null) return null;

    expanded.push(...replacement);
  }

  return expanded;
}

function expandVarCall(token: unknown, ident: string, vars: CrVarTable, seen: ReadonlySet<string>, isRuntimeVar: CrIsRuntimeVar): unknown[] | null {
  const fallback = varFallback(token);

  if (isRuntimeVar(ident)) {
    if (fallback == null || fallback.length === 0) return [token];

    const expandedFallback = expandVars(fallback, vars, seen, isRuntimeVar);
    if (expandedFallback == null) return null;

    const node = asObject(token);

    return [{...node, value: {...asObject(node?.value), fallback: expandedFallback}}];
  }

  const definition = seen.has(ident) ? undefined : vars.get(ident);
  if (definition !== undefined) {
    return expandVars(definition, vars, new Set([...seen, ident]), isRuntimeVar);
  }

  return fallback == null ? null : expandVars(fallback, vars, seen, isRuntimeVar);
}

export function expandedDeclarationText(tokens: readonly unknown[], context: CrEmitContext): string | null {
  const expanded = expandVars(tokens, context.vars, new Set(), context.isRuntimeVar);
  if (expanded == null) return null;

  const text = stringifyTokenList(expanded);

  return text == null || text.length === 0 ? null : text;
}

const VAR_CALL = /(?<![\w-])var\(/g;

export function findVarCall(text: string, from: number): number {
  const pattern = new RegExp(VAR_CALL);
  pattern.lastIndex = from;

  return pattern.exec(text)?.index ?? -1;
}

export function containsVarCall(text: string): boolean {
  return findVarCall(text, 0) >= 0;
}

export function stringifyVarTokens(tokens: readonly TokenOrValue[], vars: CrVarTable): string | null {
  const expanded = expandVars(trimWhitespaceTokens(tokens), vars, new Set(), NEVER_RUNTIME);
  if (expanded == null || expanded.length === 0) return null;

  const text = stringifyTokenList(expanded);
  if (text == null) return null;

  const isColorFunction = expanded.length === 1 && /^(rgba?|hsla?)\(/.test(text);

  return isColorFunction ? (parseColorText(text) ?? text) : text;
}
