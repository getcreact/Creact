import {SEP, TOKEN_BASE, TOKEN_LIMIT} from "./constants.ts";
import type {CompressedFields, LocaleFields} from "./types.ts";

const TOKEN_CHARS = /[԰-߿]/g;
const MAX_TOKEN_LENGTH = 20;
const MIN_TOKEN_SCORE = 8;

interface TokenCompression {
  readonly tokens: readonly string[];
  readonly packed: readonly string[];
}

function isTokenField(field: string): boolean {
  return field !== "_" && field !== "hc" && field !== "pc";
}

function isTokenCode(code: number): boolean {
  return code >= TOKEN_BASE && code < TOKEN_LIMIT;
}

function substringCounts(strings: readonly string[]): Map<string, number> {
  const counts = new Map<string, number>();
  for (const text of strings) {
    for (let i = 0; i < text.length; i++) {
      if (isTokenCode(text.charCodeAt(i))) continue;
      for (let length = 2; length <= MAX_TOKEN_LENGTH && i + length <= text.length; length++) {
        if (isTokenCode(text.charCodeAt(i + length - 1))) break;
        const substring = text.slice(i, i + length);
        counts.set(substring, (counts.get(substring) ?? 0) + 1);
      }
    }
  }

  return counts;
}

function bestSubstring(strings: readonly string[]): string | null {
  let best: string | null = null;
  let bestScore = 0;
  for (const [substring, count] of substringCounts(strings)) {
    if (count < 2) continue;
    const bytes = Buffer.byteLength(substring);
    const score = count * (bytes - 2) - bytes - 3;
    if (score > bestScore) {
      bestScore = score;
      best = substring;
    }
  }

  return bestScore < MIN_TOKEN_SCORE ? null : best;
}

function assertNoTokenCodes(strings: readonly string[]): void {
  for (const character of new Set(strings.join(""))) {
    if (isTokenCode(character.charCodeAt(0))) throw new Error(`token range used: ${character}`);
  }
}

function expandTokens(text: string, tokens: readonly string[]): string {
  return text.replace(TOKEN_CHARS, (character) => expandTokens(tokens[character.charCodeAt(0) - TOKEN_BASE] ?? "", tokens));
}

function tokenCompress(strings: readonly string[]): TokenCompression {
  assertNoTokenCodes(strings);
  const tokens: string[] = [];
  let packed = strings.slice();
  while (TOKEN_BASE + tokens.length < TOKEN_LIMIT) {
    const best = bestSubstring(packed);
    if (!best) break;
    const character = String.fromCharCode(TOKEN_BASE + tokens.length);
    tokens.push(best);
    packed = packed.map((text) => text.split(best).join(character));
  }

  for (let i = 0; i < tokens.length; i++) tokens[i] = expandTokens(tokens[i] ?? "", tokens);
  packed.forEach((text, i) => {
    if (expandTokens(text, tokens) !== strings[i]) throw new Error("token round trip");
  });

  return {tokens, packed};
}

function tokenFieldValues(fields: LocaleFields): string[] {
  return Object.entries(fields)
    .filter(([field]) => isTokenField(field))
    .map(([, value]) => value);
}

export function compressLocaleFields(locales: Readonly<Record<string, LocaleFields>>, patterns: string, shapes: readonly string[]): CompressedFields {
  const {tokens, packed} = tokenCompress([patterns, shapes.join(SEP), ...Object.values(locales).flatMap(tokenFieldValues)]);
  const [compressedPatterns = "", compressedShapes = "", ...values] = packed;
  let at = 0;
  for (const fields of Object.values(locales)) {
    for (const field of Object.keys(fields)) if (isTokenField(field)) fields[field] = values[at++] ?? "";
  }

  return {tokens, patterns: compressedPatterns, shapes: compressedShapes};
}
