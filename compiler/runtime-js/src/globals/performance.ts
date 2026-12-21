import {installMissing} from "./webidl/define.js";
import {CrPerformanceEntry, CrPerformanceMark, CrPerformanceMeasure} from "./performance/entries.js";
import {Timeline} from "./performance/timeline.js";
import type {CrMarkOptions, CrMeasureOptions} from "./performance/types.js";

interface CrPerformanceClock {
  now?: () => number;
  timeOrigin?: number;
}

function ensureNow(performance: CrPerformanceClock): () => number {
  if (typeof performance.now !== "function") {
    const start = Date.now();
    performance.now = () => Date.now() - start;
  }

  return performance.now.bind(performance);
}

function ensureTimeOrigin(performance: CrPerformanceClock, now: () => number): void {
  if (typeof performance.timeOrigin === "number") return;

  Object.defineProperty(performance, "timeOrigin", {
    value: Date.now() - now(),
    configurable: true,
    enumerable: true,
  });
}

function installTimeline(performance: CrPerformanceClock, timeline: Timeline): void {
  installMissing(performance, {
    mark: (name: string, options?: CrMarkOptions) => timeline.mark(name, options),
    measure: (name: string, start?: string | CrMeasureOptions, end?: string) => timeline.measure(name, start, end),
    getEntries: () => timeline.getEntries(),
    getEntriesByName: (name: string, type?: string) => timeline.getEntriesByName(name, type),
    getEntriesByType: (type: string) => timeline.getEntriesByType(type),
    clearMarks: (name?: string) => timeline.clear("mark", name),
    clearMeasures: (name?: string) => timeline.clear("measure", name),
    toJSON: () => ({timeOrigin: performance.timeOrigin}),
  });
}

export function installPerformance(globals: object): void {
  const host = globals as {performance?: CrPerformanceClock};
  const performance: CrPerformanceClock = host.performance ?? {};
  host.performance = performance;
  const now = ensureNow(performance);
  ensureTimeOrigin(performance, now);
  installTimeline(performance, new Timeline(now));
  installMissing(globals, {
    PerformanceEntry: CrPerformanceEntry,
    PerformanceMark: CrPerformanceMark,
    PerformanceMeasure: CrPerformanceMeasure,
  });
}
