import {DROP_CATEGORY_LABEL} from "../emit/drop-tables.js";
import type {CrDropCategory} from "../types.js";
import type {CrFinding} from "./types.js";

const PENDING_KEYS_SHOWN = 6;

export function dropSummary(findings: readonly CrFinding[]): string | null {
  const drops = new Map<CrDropCategory, number>();
  for (const finding of findings) {
    if (finding.kind !== "dropped") continue;

    const category = finding.category ?? "unsupported-value";
    drops.set(category, (drops.get(category) ?? 0) + 1);
  }

  if (drops.size === 0) return null;

  const counted = (Object.keys(DROP_CATEGORY_LABEL) as CrDropCategory[]).flatMap((category) => {
    const count = drops.get(category);

    return count === undefined ? [] : [{category, count}];
  });
  const total = counted.reduce((sum, {count}) => sum + count, 0);
  const counts = counted.map(({category, count}) => `${count} ${DROP_CATEGORY_LABEL[category]}`);

  return `dropped ${total} unsupported features (${counts.join(", ")})`;
}

export function pendingSummary(findings: readonly CrFinding[]): string | null {
  const pending = findings.filter((finding) => finding.kind === "not-implemented");
  if (pending.length === 0) return null;

  const keys = [...new Set(pending.map((finding) => finding.subject ?? "?"))].sort();
  const more = keys.length > PENDING_KEYS_SHOWN ? ", ..." : "";
  const shown = keys.slice(0, PENDING_KEYS_SHOWN).join(", ") + more;

  return `${pending.length} declarations compiled but not implemented natively yet (${shown})`;
}
