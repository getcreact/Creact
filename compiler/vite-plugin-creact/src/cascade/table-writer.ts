import {appendTo, emptyRecord, getOrInsert} from "../maps.js";
import type {CrStyleEntry, CrStyleTable} from "../types.js";
import {type CrCandidate, compareRank, isImportant} from "./candidate.js";
import type {CrContextKey} from "./collect.js";
import {rangeKey} from "./conditions.js";
import {liveCandidates} from "./live-candidates.js";

interface CrTablePresence {
  readonly baseKeys: ReadonlySet<string>;
  readonly mediaKeys: ReadonlyMap<string, ReadonlySet<string>>;
  readonly contexts: ReadonlyMap<string, CrContextKey>;
  readonly isLocalVar: (name: string) => boolean;
}

interface CrWrittenTables {
  readonly styles: CrStyleTable;
  readonly mq: Record<string, CrStyleTable>;
}

const UNBOUNDED_KEY = "";

function mediaOrder(candidates: readonly CrCandidate[], presence: CrTablePresence): string[] {
  const firstSeen = new Map<string, number>();
  for (const candidate of candidates) {
    const query = rangeKey(candidate.range);
    const order = candidate.rank.priority.order;
    const seen = firstSeen.get(query);
    if (seen === undefined || order < seen) firstSeen.set(query, order);
  }

  firstSeen.delete(UNBOUNDED_KEY);
  const ordered = [...firstSeen].sort(([, first], [, second]) => first - second).map(([query]) => query);

  return [...new Set([...ordered, ...presence.mediaKeys.keys()])];
}

function denseRanks(ranked: readonly CrCandidate[]): Map<CrCandidate, number> {
  const sorted = [...ranked].sort((a, b) => compareRank(a.rank, b.rank));
  const ranks = new Map<CrCandidate, number>();
  let rank = 0;
  let previous: CrCandidate | undefined;
  for (const candidate of sorted) {
    if (previous === undefined || compareRank(previous.rank, candidate.rank) !== 0) rank++;

    ranks.set(candidate, rank);
    previous = candidate;
  }

  return ranks;
}

function hasDistinctRanks(candidates: readonly CrCandidate[]): boolean {
  const [first] = candidates;

  return first !== undefined && candidates.some((candidate) => compareRank(candidate.rank, first.rank) !== 0);
}

function compactRanks(ranks: ReadonlyMap<string, number>): number | Record<string, number> {
  const [only, ...others] = new Set(ranks.values());

  return only !== undefined && others.length === 0 ? only : Object.fromEntries(ranks);
}

function withoutEmptyTables(tables: Record<string, CrStyleTable>): Record<string, CrStyleTable> {
  return Object.fromEntries(Object.entries(tables).filter(([, table]) => Object.keys(table).length > 0));
}

function appendMetadata(entry: CrStyleEntry, key: "_important" | "_local", prop: string): void {
  entry[key] ??= [];
  (entry[key] as string[]).push(prop);
}

class TableWriter {
  readonly styles: CrStyleTable = emptyRecord();

  readonly mq: Record<string, CrStyleTable> = emptyRecord();

  private readonly ranks = new Map<CrStyleEntry, Map<string, number>>();

  constructor(
    order: readonly string[],
    private readonly presence: CrTablePresence,
  ) {
    for (const query of order) this.mq[query] = emptyRecord();
  }

  entry(query: string, key: string): CrStyleEntry {
    const table = this.tableFor(query);
    table[key] ??= this.emptyEntry(key);

    return table[key];
  }

  private tableFor(query: string): CrStyleTable {
    if (query === UNBOUNDED_KEY) return this.styles;

    this.mq[query] ??= emptyRecord();

    return this.mq[query];
  }

  private emptyEntry(key: string): CrStyleEntry {
    const context = this.presence.contexts.get(key);

    return context ? {_target: context.target, _when: context.when} : {};
  }

  write(candidate: CrCandidate, rank: number | undefined): void {
    const {prop} = candidate;
    const entry = this.entry(rangeKey(candidate.range), candidate.key);
    entry[prop] = candidate.value;
    if (rank !== undefined) getOrInsert(this.ranks, entry, () => new Map()).set(prop, rank);

    if (isImportant(candidate)) appendMetadata(entry, "_important", prop);

    if (this.presence.isLocalVar(prop)) appendMetadata(entry, "_local", prop);
  }

  finish(): CrWrittenTables {
    for (const [entry, ranks] of this.ranks) entry._rank = compactRanks(ranks);

    return {styles: this.styles, mq: withoutEmptyTables(this.mq)};
  }
}

export function writeTables(candidates: readonly CrCandidate[], presence: CrTablePresence): CrWrittenTables {
  const writer = new TableWriter(mediaOrder(candidates, presence), presence);
  for (const key of presence.baseKeys) writer.entry(UNBOUNDED_KEY, key);
  for (const [query, keys] of presence.mediaKeys) {
    for (const key of keys) writer.entry(query, key);
  }

  const byProp = new Map<string, CrCandidate[]>();
  for (const candidate of candidates) appendTo(byProp, candidate.prop, candidate);
  const live: CrCandidate[] = [];
  const competing: CrCandidate[] = [];
  for (const group of byProp.values()) {
    const kept = liveCandidates(group);
    live.push(...kept);
    if (hasDistinctRanks(kept)) competing.push(...kept);
  }

  const ranks = denseRanks(competing);
  for (const candidate of live) writer.write(candidate, ranks.get(candidate));

  return writer.finish();
}
