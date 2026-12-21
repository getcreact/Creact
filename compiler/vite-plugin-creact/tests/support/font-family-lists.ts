import {transform} from "lightningcss";

const NATIVE_WHITESPACE = " \t\n\r";

function trimNativeWhitespace(text: string): string {
  let start = 0;
  let end = text.length;
  while (start < end && NATIVE_WHITESPACE.includes(text.charAt(start))) start += 1;
  while (end > start && NATIVE_WHITESPACE.includes(text.charAt(end - 1))) end -= 1;

  return text.slice(start, end);
}

function stripOuterQuotes(text: string): string {
  const quote = text.charAt(0);
  const quoted = text.length >= 2 && (quote === '"' || quote === "'") && text.endsWith(quote);

  return quoted ? text.slice(1, -1) : text;
}

function familyName(text: string): string {
  return trimNativeWhitespace(stripOuterQuotes(trimNativeWhitespace(text)));
}

function pushFamily(families: string[], text: string): void {
  const name = familyName(text);
  if (name.length > 0) families.push(name);
}

export function nativeFamilyList(value: string): string[] {
  const families: string[] = [];
  let current = "";
  let quote = "";
  for (const character of value) {
    if (quote === "" && character === ",") {
      pushFamily(families, current);
      current = "";
      continue;
    }

    current += character;
    if (quote !== "" && character === quote) quote = "";
    else if (quote === "" && (character === '"' || character === "'")) quote = character;
  }
  pushFamily(families, current);

  return families;
}

export function cssFamilyList(value: string): string[] | null {
  let families: string[] | null = null;
  transform({
    filename: "font-family.css",
    code: Buffer.from(`.y{font-family:${value}}`),
    errorRecovery: true,
    visitor: {
      Declaration(declaration: {property: string; value?: unknown}) {
        if (declaration.property === "font-family" && Array.isArray(declaration.value)) families = declaration.value as string[];
      },
    },
  });

  return families;
}
