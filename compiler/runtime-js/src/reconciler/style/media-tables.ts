import {reportMissingFeature} from "../features.js";
import {checkTableCanMatch} from "./context-matcher.js";
import type {CrViewportTest} from "./media-query.js";
import type {CrPlatformValues} from "./platform-values.js";
import type {CrStyleTable} from "./types.js";
import {noteViewportChanged} from "./viewport.js";

interface CrMqEntry {
  test: CrViewportTest;
  table: CrStyleTable;
}

interface CrMediaQueries {
  parse(query: string): CrViewportTest | null;
  platform(): CrPlatformValues;
}

const NO_TABLES: CrStyleTable[] = [];

let mediaQueries: CrMediaQueries | null = null;

let cachedEntries: CrMqEntry[] | null = null;

let cachedActive: CrStyleTable[] | null = null;

let cachedActiveFor: CrPlatformValues | null = null;

const warnedQueries = new Set<string>();

function warnUnsupported(query: string): void {
  if (warnedQueries.has(query)) return;

  warnedQueries.add(query);
  console.warn(`creact: @media "${query}" is not supported, so its styles never apply`);
}

export function setMediaQueries(next: CrMediaQueries | null): void {
  mediaQueries = next;
  cachedEntries = null;
  cachedActive = null;
}

function parseEntries(raw: Record<string, CrStyleTable>): CrMqEntry[] {
  const queries = Object.keys(raw);
  if (queries.length === 0) return [];

  if (!mediaQueries) {
    reportMissingFeature("mediaqueries", "an @media rule in the style tables");

    return [];
  }

  const out: CrMqEntry[] = [];
  for (const query of queries) {
    const test = mediaQueries.parse(query);
    if (!test) {
      warnUnsupported(query);
      continue;
    }

    checkTableCanMatch(raw[query]);
    out.push({test, table: raw[query]});
  }

  return out;
}

function mediaEntries(): CrMqEntry[] {
  cachedEntries ??= parseEntries(globalThis.__cr_styles_mq ?? {});

  return cachedEntries;
}

export function allMediaTables(): CrStyleTable[] {
  return mediaEntries().map((e) => e.table);
}

export function getMatchingMediaTables(): CrStyleTable[] {
  const entries = mediaEntries();
  if (!mediaQueries || entries.length === 0) return NO_TABLES;

  const p = mediaQueries.platform();
  if (cachedActive && cachedActiveFor === p) return cachedActive;

  cachedActive = entries.filter((e) => e.test(p)).map((e) => e.table);
  cachedActiveFor = p;

  return cachedActive;
}

export function clearMediaTables(): void {
  cachedEntries = null;
}

export function clearActiveMediaTables(): void {
  cachedActive = null;
  cachedActiveFor = null;
  noteViewportChanged();
}
