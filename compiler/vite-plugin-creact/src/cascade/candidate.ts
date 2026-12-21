import type {CrStyleValue} from "../types.js";
import type {CrPriority, CrRange} from "./types.js";
import {compareStanding} from "./priority.js";

export interface CrRankKey {
  readonly priority: CrPriority;
  readonly scope: number;
  readonly region: number;
}

export interface CrCandidate {
  readonly key: string;
  readonly family: string;
  readonly range: CrRange;
  readonly prop: string;
  readonly value: CrStyleValue | null;
  readonly rank: CrRankKey;
  readonly resetsUaDefault: boolean;
}

export function compareRank(a: CrRankKey, b: CrRankKey): number {
  return compareStanding(a.priority, b.priority) || a.priority.rule - b.priority.rule || a.scope - b.scope || a.region - b.region;
}

export function isImportant(candidate: CrCandidate): boolean {
  return candidate.rank.priority.important;
}
