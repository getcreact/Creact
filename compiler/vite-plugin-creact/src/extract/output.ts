import {emptyRecord} from "../maps.js";
import type {StyleAccumulator} from "./accumulator.js";
import type {CrResolvedOptions, CrStyleTable} from "../types.js";

interface CrStyleOutputFile {
  fileName: string;
  source: string;
}

function sortedMap<T, R>(record: Readonly<Record<string, T>>, convert: (value: T) => R): Record<string, R> {
  const sorted: Record<string, R> = emptyRecord();
  for (const key of Object.keys(record).sort()) {
    const value = record[key];
    if (value !== undefined) sorted[key] = convert(value);
  }

  return sorted;
}

function sortedKeys<T>(record: Readonly<Record<string, T>>): Record<string, T> {
  return sortedMap(record, (value) => value);
}

function sortedTable(table: CrStyleTable): CrStyleTable {
  return sortedMap(table, sortedKeys);
}

function mediaTables(mediaQueries: Readonly<Record<string, CrStyleTable>>): Record<string, CrStyleTable> {
  const tables: Record<string, CrStyleTable> = emptyRecord();
  for (const [query, table] of Object.entries(mediaQueries)) tables[query] = sortedTable(table);

  return tables;
}

export function styleOutputNames(options: CrResolvedOptions): string[] {
  return [options.styleOutputName, options.varsOutputName, options.mqOutputName, options.keyframesOutputName];
}

export function styleOutputFiles(accumulator: StyleAccumulator, options: CrResolvedOptions): CrStyleOutputFile[] {
  const contents = [sortedTable(accumulator.snapshot()), sortedKeys(accumulator.snapshotVars()), mediaTables(accumulator.snapshotMq()), accumulator.snapshotKeyframes()];

  return styleOutputNames(options).map((fileName, index) => ({
    fileName,
    source: JSON.stringify(contents[index], null, 2),
  }));
}
