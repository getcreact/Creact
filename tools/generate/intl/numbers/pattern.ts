import fail from "./fail.ts";
import type {PatternOptions} from "./types.ts";
import {CORE} from "./vocabulary.ts";

const NUMBER_TYPES = new Set(["integer", "group", "decimal", "fraction"]);
const SIGN_TYPES = new Set(["minusSign", "plusSign", "approximatelySign"]);

export function literal(text: string, where: string, forbidden = /[{}¤%|0-]/): string {
  if (forbidden.test(text)) fail(`token character in literal "${text}" (${where})`);

  return text;
}

function isNumberPart(part: Intl.NumberFormatPart): boolean {
  return NUMBER_TYPES.has(part.type) || part.type.startsWith("exponent");
}

function symbolPattern(part: Intl.NumberFormatPart, where: string, signs: boolean, forbidden: RegExp | undefined): string {
  if (SIGN_TYPES.has(part.type)) return signs ? "-" : "";
  if (part.type === "percentSign") return "%";
  if (part.type === "currency") return "¤";

  return literal(part.value, where, forbidden);
}

export function toPattern(parts: readonly Intl.NumberFormatPart[], where: string, {compact = false, signs = true, forbidden}: PatternOptions = {}): string {
  let pattern = "";
  let inNumber = false;
  for (const part of parts) {
    if (isNumberPart(part)) {
      if (!inNumber) pattern += compact ? CORE : "{0}";
      inNumber = true;
      continue;
    }
    inNumber = false;
    pattern += symbolPattern(part, where, signs, forbidden);
  }

  return pattern;
}

export function unitsAsLiterals(parts: readonly Intl.NumberFormatPart[]): Intl.NumberFormatPart[] {
  return parts.map((part) => (part.type === "unit" ? {type: "literal", value: part.value} : part));
}
