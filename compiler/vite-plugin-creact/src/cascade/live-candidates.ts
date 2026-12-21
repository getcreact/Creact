import {appendTo} from "../maps.js";
import {type CrCandidate, compareRank, isImportant} from "./candidate.js";
import {rangeWithin} from "./conditions.js";

function alwaysActiveWith(outer: CrCandidate, inner: CrCandidate): boolean {
  const sameKeyOrBase = outer.key === inner.key || outer.key === inner.family;

  return sameKeyOrBase && rangeWithin(inner.range, outer.range);
}

function shadows(winner: CrCandidate, loser: CrCandidate): boolean {
  return alwaysActiveWith(winner, loser) && compareRank(winner.rank, loser.rank) > 0;
}

function unshadowed(family: readonly CrCandidate[]): CrCandidate[] {
  return family.filter((candidate) => !family.some((other) => other !== candidate && shadows(other, candidate)));
}

function overridesSomething(reset: CrCandidate, candidates: readonly CrCandidate[]): boolean {
  return candidates.some((candidate) => candidate.value !== null && compareRank(candidate.rank, reset.rank) < 0);
}

export function liveCandidates(candidates: readonly CrCandidate[]): CrCandidate[] {
  const families = new Map<string, CrCandidate[]>();
  for (const candidate of candidates) appendTo(families, candidate.family, candidate);
  const visible = [...families.values()].flatMap(unshadowed);

  return visible.filter((candidate) => candidate.value !== null || isImportant(candidate) || candidate.resetsUaDefault || overridesSomething(candidate, visible));
}
