import collationElements from "./elements.js";
import {type CaseFirst, CaseLevel, CollationGroup, type KeyOptions, type SortKey} from "./types.js";
import {ELEMENT_SIZE} from "./weights.js";

export const CASE_FIRSTS: readonly CaseFirst[] = ["upper", "lower", "false"];

const CHUNK_SIZE = 4096;
const CASE_WEIGHT = 32;

function caseRank(caseLevel: number, caseFirst: CaseFirst): number {
  return caseFirst === "upper" ? CaseLevel.Upper - caseLevel : caseLevel;
}

function pushWeight(units: number[], weight: number): void {
  units.push(weight >>> 16, weight & 0xffff);
}

function reversePairs(units: number[]): void {
  for (let front = 0, back = units.length - 2; front < back; front += 2, back -= 2) {
    const high = units[front];
    const low = units[front + 1];
    units[front] = units[back];
    units[front + 1] = units[back + 1];
    units[back] = high;
    units[back + 1] = low;
  }
}

function unitsToString(units: readonly number[]): string {
  let out = "";
  for (let index = 0; index < units.length; index += CHUNK_SIZE) {
    out += String.fromCharCode(...units.slice(index, index + CHUNK_SIZE));
  }

  return out;
}

export function sortKey(input: string, options: KeyOptions): SortKey {
  const elements = collationElements(input, options);
  const primary: number[] = [];
  const secondary: number[] = [];
  const tertiary: number[] = [];
  const caseLevel: number[] = [];
  const bases = options.tailoring.groupBases;
  const caseBits = options.caseFirst !== "false";
  let skipMarks = false;
  for (let index = 0; index < elements.length; index += ELEMENT_SIZE) {
    const group = elements[index];
    if (options.shifted) {
      if (group === CollationGroup.Punctuation) {
        skipMarks = true;
        continue;
      }
      if (group === CollationGroup.Ignorable && skipMarks) continue;
      skipMarks = false;
    }

    const elementCase = elements[index + 4];
    if (group !== CollationGroup.Ignorable) {
      pushWeight(primary, bases[group] + elements[index + 1]);
      if (options.caseLevel) caseLevel.push(caseRank(elementCase, options.caseFirst));
    }
    if (options.strength >= 2) pushWeight(secondary, elements[index + 2]);
    if (options.strength >= 3) {
      const weight = elements[index + 3];
      tertiary.push(caseBits ? caseRank(elementCase, options.caseFirst) * CASE_WEIGHT + weight : weight);
    }
  }
  if (options.tailoring.backwardSecondary) reversePairs(secondary);

  return {primary: unitsToString(primary), caseLevel: unitsToString(caseLevel), secondary: unitsToString(secondary), tertiary: unitsToString(tertiary)};
}

function compareLevel(a: string, b: string): number {
  if (a === b) return 0;

  return a < b ? -1 : 1;
}

export function compareKeys(a: SortKey, b: SortKey): number {
  return compareLevel(a.primary, b.primary) || compareLevel(a.caseLevel, b.caseLevel) || compareLevel(a.secondary, b.secondary) || compareLevel(a.tertiary, b.tertiary);
}
