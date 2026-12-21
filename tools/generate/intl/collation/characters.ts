import type {CodePointRange} from "./types.ts";

export const BASE = new Intl.Collator("en", {sensitivity: "base"});
export const ACCENT = new Intl.Collator("en", {sensitivity: "accent"});
const VARIANT = new Intl.Collator("en");

export function character(codePoint: number): string {
  return String.fromCodePoint(codePoint);
}

export function charactersIn(ranges: readonly CodePointRange[], keep: (char: string) => boolean): string[] {
  const chars: string[] = [];
  for (const [first, last] of ranges) {
    for (let codePoint = first; codePoint <= last; codePoint++) if (keep(character(codePoint))) chars.push(character(codePoint));
  }

  return chars;
}

export function equalGroups(chars: readonly string[], collator = BASE): string[][] {
  const groups: string[][] = [];
  for (const char of [...chars].sort(VARIANT.compare)) {
    const group = groups[groups.length - 1];
    if (group && collator.compare(group[0] ?? "", char) === 0) group.push(char);
    else groups.push([char]);
  }

  return groups;
}

export function isCompatibilityVariant(char: string): boolean {
  const decomposed = char.normalize("NFKD");

  return decomposed !== char && BASE.compare(char, decomposed) === 0;
}
