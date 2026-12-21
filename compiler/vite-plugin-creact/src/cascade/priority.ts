import type {CrPriority} from "./types.js";

export function compareStanding(a: CrPriority, b: CrPriority): number {
  if (a.important !== b.important) return a.important ? 1 : -1;

  if (a.layerRank !== b.layerRank) {
    return a.important ? b.layerRank - a.layerRank : a.layerRank - b.layerRank;
  }

  return a.specificity - b.specificity;
}

export function comparePriority(a: CrPriority, b: CrPriority): number {
  return compareStanding(a, b) || a.order - b.order;
}

export function byPriority<T extends {priority: CrPriority}>(items: readonly T[]): T[] {
  return [...items].sort((a, b) => comparePriority(a.priority, b.priority));
}
