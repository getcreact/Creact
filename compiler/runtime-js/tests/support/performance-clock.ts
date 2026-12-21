import {installPerformance} from "../../src/globals/performance.js";

export interface InstalledPerformanceEntry {
  name: string;
  entryType: string;
  startTime: number;
  duration: number;
  detail?: unknown;
  toJSON(): Record<string, unknown>;
}

export interface InstalledPerformance {
  now: () => number;
  timeOrigin: number;
  mark(name: string, options?: {startTime?: number; detail?: unknown}): InstalledPerformanceEntry;
  measure(name: string, start?: string | Record<string, unknown>, end?: string): InstalledPerformanceEntry;
  getEntries(): InstalledPerformanceEntry[];
  getEntriesByName(name: string, type?: string): InstalledPerformanceEntry[];
  getEntriesByType(type: string): InstalledPerformanceEntry[];
  clearMarks(name?: string): void;
  clearMeasures(name?: string): void;
  toJSON(): {timeOrigin: number};
}

export interface PerformanceClock {
  perf: InstalledPerformance;
  clock: {t: number};
  scope: Record<string, unknown>;
}

export function installClockedPerformance(): PerformanceClock {
  const clock = {t: 100};
  const scope: Record<string, unknown> = {performance: {now: () => clock.t}};
  installPerformance(scope);

  return {perf: scope.performance as InstalledPerformance, clock, scope};
}

export function entryNames(entries: readonly InstalledPerformanceEntry[]): string[] {
  return entries.map((entry) => entry.name);
}
