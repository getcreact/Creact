import {lcssColorToHex} from "./color.js";
import {asArray, asObject, typeTag} from "./lcss.js";
import {effectNum, numberText, percentText, timeText} from "./number-format.js";
import {lcssAngleToDeg} from "./units.js";
import type {CrNode} from "./types.js";

const PUNCTUATION_TEXT: Readonly<Record<string, string>> = {
  comma: ",",
  colon: ":",
  semicolon: ";",
  "parenthesis-block": "(",
  "close-parenthesis": ")",
  "square-bracket-block": "[",
  "close-square-bracket": "]",
  "curly-bracket-block": "{",
  "close-curly-bracket": "}",
};

function isWhitespaceToken(token: unknown): boolean {
  const node = asObject(token);

  return node?.type === "token" && typeTag(node.value) === "white-space";
}

export function stripWhitespaceTokens<T>(tokens: readonly T[]): T[] {
  return tokens.filter((token) => !isWhitespaceToken(token));
}

export function trimWhitespaceTokens<T>(tokens: readonly T[]): T[] {
  let start = 0;
  let end = tokens.length;
  while (start < end && isWhitespaceToken(tokens[start])) start++;
  while (end > start && isWhitespaceToken(tokens[end - 1])) end--;

  return tokens.slice(start, end);
}

function unitText(value: number, unit: unknown): string {
  return `${numberText(value)}${typeof unit === "string" ? unit : ""}`;
}

function rawTokenText(inner: CrNode): string | null {
  const value = inner.value;
  switch (inner.type) {
    case "number":
      return typeof value === "number" ? numberText(value) : null;
    case "percentage":
      return typeof value === "number" ? percentText(value) : null;
    case "dimension":
      return typeof value === "number" ? unitText(value, inner.unit) : null;
    case "ident":
    case "string":
      return typeof value === "string" ? value : null;
    case "hash":
    case "id-hash":
      return typeof value === "string" ? `#${value}` : null;
    case "at-keyword":
      return typeof value === "string" ? `@${value}` : null;
    case "delim":
      return typeof value === "string" ? value : null;
    default:
      return PUNCTUATION_TEXT[typeTag(inner)] ?? null;
  }
}

function functionText(call: CrNode | null): string | null {
  const args = asArray(call?.arguments);
  if (call == null || typeof call.name !== "string" || args == null) return null;

  const inner = stringifyTokenList(args);

  return inner == null ? null : `${call.name}(${inner})`;
}

function channelText(value: unknown): string {
  return numberText(typeof value === "number" && Number.isFinite(value) ? value : 0);
}

function unresolvedColorText(color: CrNode | null): string | null {
  if (color == null) return null;

  const alpha = stringifyTokenList(asArray(color.alpha) ?? []);
  if (alpha == null) return null;

  if (color.type === "rgb") return `rgb(${channelText(color.r)} ${channelText(color.g)} ${channelText(color.b)} / ${alpha})`;

  if (color.type === "hsl") return `hsl(${channelText(color.h)} ${channelText(color.s)}% ${channelText(color.l)}% / ${alpha})`;

  return null;
}

export function stringifyToken(token: unknown): string | null {
  if (typeof token === "string") return token;

  if (typeof token === "number") return numberText(token);

  const node = asObject(token);
  if (node == null) return null;

  const value = asObject(node.value);

  switch (node.type) {
    case "token":
      return value == null ? null : rawTokenText(value);
    case "color":
      return lcssColorToHex(node.value);
    case "length":
    case "dimension":
      return value == null ? null : stringifyToken(value);
    case "percentage":
      return typeof node.value === "number" ? percentText(node.value) : null;
    case "angle": {
      const deg = lcssAngleToDeg(node.value);

      return deg == null ? null : `${effectNum(deg)}deg`;
    }
    case "time":
      return timeText(node.value);
    case "url":
      return typeof value?.url === "string" ? `url(${value.url})` : null;
    case "dashed-ident":
      return typeof node.value === "string" ? node.value : null;
    case "function":
      return functionText(value);
    case "unresolved-color":
      return unresolvedColorText(value);
    case "var":
      return stringifyVarCall(node);
    default:
      return typeof node.unit === "string" && typeof node.value === "number" ? unitText(node.value, node.unit) : null;
  }
}

export function stringifyTokenList(tokens: readonly unknown[]): string | null {
  let text = "";
  for (const token of tokens) {
    if (isWhitespaceToken(token)) {
      if (text.length > 0 && !text.endsWith(" ")) text += " ";

      continue;
    }

    const piece = stringifyToken(token);
    if (piece == null) return null;

    text += piece;
  }

  return text.trim();
}

export function varIdent(token: unknown): string | null {
  const node = asObject(token);
  if (node == null || node.type !== "var") return null;

  const ident = asObject(asObject(node.value)?.name)?.ident;

  return typeof ident === "string" ? ident : null;
}

export function varFallback(token: unknown): readonly unknown[] | null {
  return asArray(asObject(asObject(token)?.value)?.fallback);
}

function stringifyVarCall(token: unknown): string | null {
  const ident = varIdent(token);
  if (ident == null) return null;

  const fallback = varFallback(token);
  const rendered = fallback && fallback.length > 0 ? stringifyTokenList(fallback) : null;

  return rendered ? `var(${ident}, ${rendered})` : `var(${ident})`;
}
