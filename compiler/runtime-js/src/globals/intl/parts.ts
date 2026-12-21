import type {Part, RangePart, RangeSource} from "./types.js";

export function partsToString(parts: readonly Part[]): string {
  let text = "";
  for (const part of parts) text += part.value;

  return text;
}

export function tagParts(parts: readonly Part[], source: RangeSource): RangePart[] {
  return parts.map((part) => ({type: part.type, value: part.value, source}));
}

function samePart(part: Part, other: Part | undefined): boolean {
  return part.type === other?.type && part.value === other.value;
}

export function sameParts(first: readonly Part[], second: readonly Part[]): boolean {
  return first.length === second.length && first.every((part, index) => samePart(part, second[index]));
}
