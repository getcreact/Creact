import {SHORTHAND_LONGHANDS} from "../prop-order.js";
import type {CrStyleObject} from "./types.js";

export interface CrClassStyle {
  normal: CrStyleObject;
  important: CrStyleObject | null;
  usesElementVars: boolean;
}

type CrRanks = number | Readonly<Record<string, number>>;

const METADATA_PREFIX = 95;

function isMetadataKey(key: string): boolean {
  return key.charCodeAt(0) === METADATA_PREFIX;
}

function ranksOf(entry: CrStyleObject): CrRanks | undefined {
  return entry._rank as CrRanks | undefined;
}

function rankIn(ranks: CrRanks | undefined, key: string): number {
  if (typeof ranks === "number") return ranks;

  return ranks?.[key] ?? 0;
}

function importantOf(entry: CrStyleObject): readonly string[] | undefined {
  return entry._important as readonly string[] | undefined;
}

export class CrCascadeMerge {
  private readonly values = new Map<string, unknown>();

  private readonly ranks = new Map<string, number>();

  private readonly important = new Set<string>();

  add(entry: CrStyleObject | undefined): void {
    if (!entry) return;

    const ranks = ranksOf(entry);
    const important = importantOf(entry);
    for (const key in entry) {
      if (isMetadataKey(key)) continue;

      const rank = rankIn(ranks, key);
      const held = this.ranks.get(key);
      if (held !== undefined && rank < held) continue;

      this.values.set(key, entry[key]);
      this.ranks.set(key, rank);
      if (important?.includes(key)) this.important.add(key);
      else this.important.delete(key);
      this.overrideLonghands(key, rank);
    }
  }

  private overrideLonghands(shorthand: string, rank: number): void {
    for (const longhand of SHORTHAND_LONGHANDS[shorthand] ?? []) {
      if ((this.ranks.get(longhand) ?? rank) >= rank) continue;

      this.values.delete(longhand);
      this.ranks.set(longhand, rank);
    }
  }

  result(): CrClassStyle {
    const normal: CrStyleObject = {};
    let important: CrStyleObject | null = null;
    for (const [key, value] of this.values) {
      if (this.important.has(key)) {
        important ??= {};
        important[key] = value;
      } else if (value !== null) {
        normal[key] = value;
      }
    }

    return {normal, important, usesElementVars: false};
  }
}
