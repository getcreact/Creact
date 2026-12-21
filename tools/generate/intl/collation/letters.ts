import {ACCENT, BASE, charactersIn, equalGroups, isCompatibilityVariant} from "./characters.ts";
import type {CodePointRange, ScriptLetters} from "./types.ts";

const LETTER_PAIRS = Array.from({length: 26 * 26}, (_, i) => String.fromCharCode(97 + Math.floor(i / 26), 97 + (i % 26)));

function isPlainLetter(char: string): boolean {
  return char.normalize("NFD") === char && char.normalize("NFKD") === char;
}

function isOrderedComposite(char: string): boolean {
  const decomposed = char.normalize("NFD");

  return decomposed !== char && BASE.compare(char, [...decomposed][0] ?? "") !== 0;
}

function variantNotes(group: readonly string[], representative: string): string[] {
  return group
    .filter((char) => char !== representative && char.normalize("NFD") === char && !isCompatibilityVariant(char))
    .map((char) => `variant ${char} of ${representative} (${ACCENT.compare(char, representative) ? "secondary" : "tertiary"})`);
}

export function letters(ranges: readonly CodePointRange[]): ScriptLetters {
  const chars = charactersIn(ranges, (char) => /\p{L}/u.test(char) && char === char.toLowerCase());
  const order: string[] = [];
  const notes: string[] = [];
  for (const group of equalGroups(chars)) {
    const representative = group.find(isPlainLetter);
    if (representative === undefined) {
      const first = group[0] ?? "";
      if (isOrderedComposite(first)) order.push(first);
      continue;
    }

    const expansion = LETTER_PAIRS.find((pair) => BASE.compare(representative, pair) === 0);
    if (expansion) {
      notes.push(`expansion ${representative} = ${expansion}`);
      continue;
    }
    order.push(representative);
    notes.push(...variantNotes(group, representative));
  }

  return {order: order.join(""), notes};
}
