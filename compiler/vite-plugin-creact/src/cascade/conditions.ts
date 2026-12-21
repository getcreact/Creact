import {featuresContradict, isNegatedAtom, negateAtom} from "./condition-features.js";
import type {CrBound, CrCondition, CrRange} from "./types.js";

export const UNBOUNDED: CrRange = {};

export const ALWAYS: CrCondition = [UNBOUNDED];

export const NEVER: CrCondition = [];

const MIN_BOUNDS = ["minWidth", "minHeight"] as const;

const MAX_BOUNDS = ["maxWidth", "maxHeight"] as const;

const SERIALIZE_ORDER: readonly [CrBound, string][] = [
  ["maxHeight", "max-height"],
  ["minHeight", "min-height"],
  ["maxWidth", "max-width"],
  ["minWidth", "min-width"],
];

const STRICT_STEP_PX = 0.02;

function stepped(px: number, direction: number): number {
  return Math.round((px + direction * STRICT_STEP_PX) * 10000) / 10000;
}

export function strictlyAbove(px: number): number {
  return stepped(px, 1);
}

export function strictlyBelow(px: number): number {
  return stepped(px, -1);
}

const COMPLEMENT: Readonly<Record<CrBound, readonly [CrBound, (px: number) => number]>> = {
  minWidth: ["maxWidth", strictlyBelow],
  maxWidth: ["minWidth", strictlyAbove],
  minHeight: ["maxHeight", strictlyBelow],
  maxHeight: ["minHeight", strictlyAbove],
};

function tighterMin(a: number | undefined, b: number | undefined): number | undefined {
  if (a === undefined) return b;

  if (b === undefined) return a;

  return Math.max(a, b);
}

function tighterMax(a: number | undefined, b: number | undefined): number | undefined {
  if (a === undefined) return b;

  if (b === undefined) return a;

  return Math.min(a, b);
}

function isEmpty(range: CrRange): boolean {
  const widthEmpty = range.minWidth !== undefined && range.maxWidth !== undefined && range.minWidth > range.maxWidth;
  const heightEmpty = range.minHeight !== undefined && range.maxHeight !== undefined && range.minHeight > range.maxHeight;

  return widthEmpty || heightEmpty;
}

function compact(bounds: Record<CrBound, number | undefined>): CrRange {
  const range: Partial<Record<CrBound, number>> = {};
  for (const [bound] of SERIALIZE_ORDER) {
    const value = bounds[bound];
    if (value !== undefined) range[bound] = value;
  }

  return range;
}

function intersectFeatures(a: CrRange, b: CrRange): CrRange | null {
  const atoms = new Set([...(a.features ?? []), ...(b.features ?? [])]);
  if (atoms.size === 0) return {};

  return featuresContradict(atoms) ? null : {features: [...atoms].sort()};
}

export function intersectRanges(a: CrRange, b: CrRange): CrRange | null {
  const features = intersectFeatures(a, b);
  if (features === null) return null;

  const merged = compact({
    minWidth: tighterMin(a.minWidth, b.minWidth),
    maxWidth: tighterMax(a.maxWidth, b.maxWidth),
    minHeight: tighterMin(a.minHeight, b.minHeight),
    maxHeight: tighterMax(a.maxHeight, b.maxHeight),
  });

  return isEmpty(merged) ? null : {...merged, ...features};
}

function minBoundsWithin(inner: CrRange, outer: CrRange): boolean {
  return MIN_BOUNDS.every((bound) => {
    const limit = outer[bound];
    const own = inner[bound];

    return limit === undefined || (own !== undefined && own >= limit);
  });
}

function maxBoundsWithin(inner: CrRange, outer: CrRange): boolean {
  return MAX_BOUNDS.every((bound) => {
    const limit = outer[bound];
    const own = inner[bound];

    return limit === undefined || (own !== undefined && own <= limit);
  });
}

export function rangeWithin(inner: CrRange, outer: CrRange): boolean {
  if (!minBoundsWithin(inner, outer) || !maxBoundsWithin(inner, outer)) return false;

  const own = inner.features ?? [];

  return (outer.features ?? []).every((atom) => own.includes(atom));
}

export function isUnbounded(range: CrRange): boolean {
  return !range.features?.length && SERIALIZE_ORDER.every(([bound]) => range[bound] === undefined);
}

function includesRange(ranges: readonly CrRange[], range: CrRange): boolean {
  const key = rangeKey(range);

  return ranges.some((existing) => rangeKey(existing) === key);
}

export function andConditions(a: CrCondition, b: CrCondition): CrCondition {
  const ranges: CrRange[] = [];
  for (const left of a) {
    for (const right of b) {
      const both = intersectRanges(left, right);
      if (both && !includesRange(ranges, both)) ranges.push(both);
    }
  }

  return ranges;
}

export function orConditions(a: CrCondition, b: CrCondition): CrCondition {
  const ranges = [...a];
  for (const range of b) if (!includesRange(ranges, range)) ranges.push(range);

  return ranges;
}

function negateRange(range: CrRange): CrCondition {
  const ranges: CrRange[] = [];
  for (const [bound] of SERIALIZE_ORDER) {
    const value = range[bound];
    if (value === undefined) continue;

    const [opposite, step] = COMPLEMENT[bound];
    ranges.push({[opposite]: step(value)});
  }

  for (const atom of range.features ?? []) ranges.push({features: [negateAtom(atom)]});

  return ranges;
}

export function notCondition(condition: CrCondition): CrCondition {
  let negated: CrCondition = ALWAYS;
  for (const range of condition) negated = andConditions(negated, negateRange(range));

  return negated;
}

export function conditionAppliesIn(condition: CrCondition, region: CrRange): boolean {
  return condition.some((range) => rangeWithin(region, range));
}

function atomKey(atom: string): string {
  return isNegatedAtom(atom) ? `(not (${negateAtom(atom)}))` : `(${atom})`;
}

export function rangeKey(range: CrRange): string {
  const parts: string[] = [];
  for (const [bound, feature] of SERIALIZE_ORDER) {
    const value = range[bound];
    if (value !== undefined) parts.push(`(${feature}: ${value}px)`);
  }

  for (const atom of [...(range.features ?? [])].sort()) parts.push(atomKey(atom));

  return parts.join(" and ");
}
