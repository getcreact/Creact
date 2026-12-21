import {BASE, charactersIn, equalGroups, isCompatibilityVariant} from "./characters.ts";
import type {CodePointRange} from "./types.ts";

type PunctuationSection = "PUNCT" | "SYMBOLS" | "CURRENCY";

const SHIFTED = new Intl.Collator("en", {sensitivity: "base", ignorePunctuation: true});

const PUNCTUATION_RANGES: readonly CodePointRange[] = [
  [0x09, 0x0d],
  [0x20, 0x7e],
  [0x85, 0x85],
  [0xa0, 0xbf],
  [0xd7, 0xd7],
  [0xf7, 0xf7],
  [0x2010, 0x205e],
  [0x20a0, 0x20c0],
  [0x2100, 0x214f],
  [0x2190, 0x2199],
  [0x2200, 0x2212],
  [0x3000, 0x303f],
];

function sortsAsPunctuation(char: string): boolean {
  if (/\p{L}|\p{N}|\p{M}|\p{Cf}/u.test(char)) return false;
  if (isCompatibilityVariant(char)) return false;

  return BASE.compare(char, "0") < 0;
}

function punctuationSection(char: string): PunctuationSection {
  if (SHIFTED.compare(`a${char}b`, "ab") === 0) return "PUNCT";

  return /\p{Sc}/u.test(char) ? "CURRENCY" : "SYMBOLS";
}

export function punctuation() {
  const sections: Record<PunctuationSection, string[]> = {PUNCT: [], SYMBOLS: [], CURRENCY: []};
  const variants: string[] = [];
  for (const group of equalGroups(charactersIn(PUNCTUATION_RANGES, sortsAsPunctuation))) {
    const first = group[0] ?? "";
    sections[punctuationSection(first)].push(first);
    if (group.length > 1) variants.push(group.join(""));
  }

  return {...sections, variants};
}
