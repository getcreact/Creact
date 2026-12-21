import sameJson from "./same-json.ts";
import type {CompactLists, CompressedNumberData, NumberDataDiff} from "./types.ts";

const COMPACT_KEYS: readonly (keyof CompactLists)[] = ["s", "l", "c"];

function changedSlots(list: readonly string[], base: readonly string[]): string[] {
  const slots = list.map((entry, i) => {
    if (entry === base[i]) return "";

    return entry === "" ? "~" : entry;
  });
  while (slots.at(-1) === "") slots.pop();

  return slots;
}

function changedEntries(record: Readonly<Record<string, string[]>>, base: Readonly<Record<string, string[]>>): Record<string, string[]> {
  return Object.fromEntries(Object.entries(record).filter(([key, value]) => !sameJson(value, base[key])));
}

function changedCompactLists(lists: CompactLists, base: CompactLists): Partial<CompactLists> {
  const changed: Partial<CompactLists> = {};
  for (const key of COMPACT_KEYS) {
    if (!sameJson(lists[key], base[key])) changed[key] = lists[key];
  }

  return changed;
}

export default function diffFromBase(full: CompressedNumberData, base: CompressedNumberData): NumberDataDiff {
  const diff: NumberDataDiff = {};
  if (!sameJson(full.sym, base.sym)) diff.sym = full.sym;
  if (!sameJson(full.grp, base.grp)) diff.grp = full.grp;
  if (!sameJson(full.pat, base.pat)) diff.pat = full.pat;
  if (full.rng !== base.rng) diff.rng = full.rng;
  if (!sameJson(full.cmp, base.cmp)) diff.cmp = changedCompactLists(full.cmp, base.cmp);
  if (!sameJson(full.cur, base.cur)) diff.cur = changedSlots(full.cur, base.cur);
  if (full.cun !== base.cun) diff.cun = full.cun;
  if (!sameJson(full.unit, base.unit)) diff.unit = changedSlots(full.unit, base.unit);
  if (!sameJson(full.per, base.per)) diff.per = full.per;
  if (!sameJson(full.perUnit, base.perUnit)) diff.perUnit = changedEntries(full.perUnit, base.perUnit);
  if (!sameJson(full.cmpd, base.cmpd)) diff.cmpd = changedEntries(full.cmpd, base.cmpd);

  return diff;
}
