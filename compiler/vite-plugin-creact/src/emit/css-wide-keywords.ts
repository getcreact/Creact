import type {Declaration, TokenOrValue} from "lightningcss";

import {EFFECT_PROPS, KNOWN_PROPS, kebabToCamel} from "./prop-tables.js";
import {asArray, asObject} from "../values/lcss.js";
import {stripWhitespaceTokens} from "../values/tokens.js";
import type {CrEmitContext} from "../types.js";

export const CSS_WIDE_KEYWORDS: ReadonlySet<string> = new Set<string>(["inherit", "initial", "unset", "revert", "revert-layer"]);

const NATIVELY_INHERITED: ReadonlySet<string> = new Set<string>([
  "color",
  "font-family",
  "font-size",
  "font-weight",
  "letter-spacing",
  "line-height",
  "text-align",
  "text-shadow",
  "text-transform",
  "white-space",
]);

interface CrCssWideKeyword {
  readonly property: string;
  readonly keyword: string;
}

function asKeyword(value: unknown): string | null {
  if (typeof value !== "string") return null;

  const keyword = value.toLowerCase();

  return CSS_WIDE_KEYWORDS.has(keyword) ? keyword : null;
}

function keywordFromTokens(tokens: readonly TokenOrValue[] | undefined): string | null {
  if (!Array.isArray(tokens)) return null;

  const meaningful = stripWhitespaceTokens(tokens);
  if (meaningful.length !== 1) return null;

  const token = asObject(meaningful[0]);
  if (token == null || token.type !== "token") return null;

  const inner = asObject(token.value);
  if (inner == null || inner.type !== "ident") return null;

  return asKeyword(inner.value);
}

function keywordFromParsedValue(value: unknown): string | null {
  const direct = asKeyword(value);
  if (direct !== null) return direct;

  const list = asArray(value);

  return list?.length === 1 ? keywordFromListItem(list[0]) : null;
}

function keywordFromListItem(item: unknown): string | null {
  return asKeyword(item) ?? asKeyword(asObject(asObject(item)?.property)?.property);
}

export function cssWideKeywordDeclaration(declaration: Declaration): CrCssWideKeyword | null {
  if (!declaration || typeof declaration !== "object") return null;

  if (declaration.property === "unparsed") {
    const property: unknown = declaration.value?.propertyId?.property;
    if (typeof property !== "string") return null;

    const keyword = keywordFromTokens(declaration.value?.value);

    return keyword === null ? null : {property, keyword};
  }

  if (declaration.property === "custom") {
    const property: unknown = declaration.value?.name;
    if (typeof property !== "string" || property.startsWith("--")) return null;

    const keyword = keywordFromTokens(declaration.value?.value);

    return keyword === null ? null : {property, keyword};
  }

  if (typeof declaration.property !== "string") return null;

  const keyword = keywordFromParsedValue(declaration.value);

  return keyword === null ? null : {property: declaration.property, keyword};
}

export function handlesCssWideKeyword(property: string): boolean {
  return KNOWN_PROPS.has(kebabToCamel(property)) || EFFECT_PROPS.has(property);
}

export function emitCssWideKeyword(context: CrEmitContext, property: string, keyword: string): void {
  if (keyword === "unset") return;

  const inherited = NATIVELY_INHERITED.has(property);

  if (keyword === "inherit") {
    if (inherited) return;

    context.drop("unsupported-value", `${property}: inherit (${property} is not inherited by the runtime)`);

    return;
  }

  if (!inherited) return;

  context.drop("unsupported-value", `${property}: ${keyword} (an inherited property cannot be reset to its initial value)`);
}
