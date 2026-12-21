import type {CrCandidate, CrRankKey} from "./candidate.js";
import type {CrVarItem} from "./types.js";
import type {CrVarResolver} from "./var-resolver.js";

interface CrDefinitionScope {
  readonly key: string;
  readonly family: string;
  readonly scopeKeys: readonly string[];
  readonly scope: number;
}

const VAR_NAME = /var\(\s*(--[\w\u{80}-\u{10FFFF}-]+)/gu;

function isDefinition(candidate: CrCandidate): boolean {
  return candidate.prop.startsWith("--");
}

export function referencedVarNames(text: string): string[] {
  return [...text.matchAll(VAR_NAME)].flatMap((match) => match[1] ?? []);
}

function addReferencedNames(value: unknown, out: Set<string>): void {
  if (typeof value === "string") for (const name of referencedVarNames(value)) out.add(name);
}

export function definitionCandidates(items: readonly CrVarItem[], at: CrDefinitionScope, resolver: CrVarResolver): CrCandidate[] {
  return items.flatMap((item) =>
    item.condition.map((range) => {
      const rank: CrRankKey = {priority: item.priority, scope: at.scope, region: 0};
      const value = resolver.definitionText(item, at.scopeKeys, range);

      return {
        key: at.key,
        family: at.family,
        range,
        prop: item.name,
        value,
        rank,
        resetsUaDefault: false,
      };
    }),
  );
}

export function withoutUnusedDefinitions(candidates: readonly CrCandidate[]): CrCandidate[] {
  const used = new Set<string>();
  for (const candidate of candidates) if (!isDefinition(candidate)) addReferencedNames(candidate.value, used);
  let pending = candidates.filter(isDefinition);
  for (let grew = true; grew; ) {
    grew = false;
    const next: CrCandidate[] = [];
    for (const candidate of pending) {
      if (!used.has(candidate.prop)) {
        next.push(candidate);
        continue;
      }

      const before = used.size;
      addReferencedNames(candidate.value, used);
      grew ||= used.size > before;
    }

    pending = next;
  }

  const unused = new Set(pending);

  return candidates.filter((candidate) => !unused.has(candidate));
}
