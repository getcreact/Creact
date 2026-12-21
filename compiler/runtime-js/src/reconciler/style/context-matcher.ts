import {reportMissingFeature} from "../features.js";
import type {CrContextFacts} from "./context-facts.js";
import type {CrAncestorWatch} from "./context-watch.js";
import type {CrContextRule, CrMatchSubject, CrProps, CrStyleObject, CrStyleTable} from "./types.js";

export interface CrContextMatch {
  readonly rules: readonly CrContextRule[];
  readonly signature: string;
}

export interface CrContextMatcher {
  facts(): CrContextFacts | null;
  mayTarget(key: string, props: CrProps): boolean;
  match(subject: CrMatchSubject, mediaTables: CrStyleTable[]): CrContextMatch;
  ancestorWatchOf(key: string, tag?: string): CrAncestorWatch | null;
  isStateWatched(key: string): boolean;
  tagRulesAreStateSensitive(tag: string | undefined): boolean;
  watchedClassesChanged(before: string, after: string): readonly string[];
  watchedAttrsChanged(before: CrProps, after: CrProps): readonly string[];
  rulesOfClass(table: CrStyleTable, cls: string): readonly CrContextRule[];
  classHasStateRule(table: CrStyleTable, cls: string): boolean;
  uaTable(): CrStyleTable;
  isUaEntry(entry: CrStyleObject): boolean;
  clear(): void;
}

export const NO_CONTEXT_MATCH: CrContextMatch = Object.freeze({rules: [], signature: ""});

const NO_RULES: readonly CrContextRule[] = Object.freeze([]);

const NO_CHANGES: readonly string[] = Object.freeze([]);

const NO_UA_TABLE: CrStyleTable = Object.freeze({});

let matcher: CrContextMatcher | null = null;

export function setContextMatcher(next: CrContextMatcher | null): void {
  matcher = next;
}

function hasContextRule(table: CrStyleTable): boolean {
  for (const key in table) if (table[key]._when !== undefined) return true;

  return false;
}

export function checkTableCanMatch(table: CrStyleTable): void {
  if (matcher !== null || !hasContextRule(table)) return;

  reportMissingFeature("selectors", "a selector that looks at the tag, attributes, state or surroundings");
}

export function contextFacts(): CrContextFacts | null {
  return matcher === null ? null : matcher.facts();
}

export function contextMayTarget(key: string, props: CrProps): boolean {
  return matcher?.mayTarget(key, props) ?? false;
}

export function matchContext(subject: CrMatchSubject, mediaTables: CrStyleTable[]): CrContextMatch {
  return matcher === null ? NO_CONTEXT_MATCH : matcher.match(subject, mediaTables);
}

export function ancestorWatchOf(key: string, tag?: string): CrAncestorWatch | null {
  return matcher === null ? null : matcher.ancestorWatchOf(key, tag);
}

export function isStateWatched(key: string): boolean {
  return matcher?.isStateWatched(key) ?? false;
}

export function tagRulesAreStateSensitive(tag: string | undefined): boolean {
  return matcher?.tagRulesAreStateSensitive(tag) ?? false;
}

export function watchedClassesChanged(before: string, after: string): readonly string[] {
  return matcher === null ? NO_CHANGES : matcher.watchedClassesChanged(before, after);
}

export function watchedAttrsChanged(before: CrProps, after: CrProps): readonly string[] {
  return matcher === null ? NO_CHANGES : matcher.watchedAttrsChanged(before, after);
}

export function contextRulesOfClass(table: CrStyleTable, cls: string): readonly CrContextRule[] {
  return matcher === null ? NO_RULES : matcher.rulesOfClass(table, cls);
}

export function classHasStateContextRule(table: CrStyleTable, cls: string): boolean {
  return matcher?.classHasStateRule(table, cls) ?? false;
}

export function uaStyleTableOrEmpty(): CrStyleTable {
  return matcher === null ? NO_UA_TABLE : matcher.uaTable();
}

export function isUaEntry(entry: CrStyleObject): boolean {
  return matcher?.isUaEntry(entry) ?? false;
}

export function clearContextMatcher(): void {
  matcher?.clear();
}
