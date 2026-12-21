import {CrDOMException} from "../dom-exception.js";
import {type CrPerformanceEntry, CrPerformanceMark, CrPerformanceMeasure, clonedDetail} from "./entries.js";
import type {CrMarkOptions, CrMeasureOptions} from "./types.js";

function measureOptionsOf(startOrOptions: string | CrMeasureOptions | undefined): CrMeasureOptions | undefined {
  return typeof startOrOptions === "object" && startOrOptions !== null ? startOrOptions : undefined;
}

function validateMeasureOptions(options: CrMeasureOptions, endMark: string | undefined): void {
  const hasAny = options.start !== undefined || options.end !== undefined || options.duration !== undefined || options.detail !== undefined;
  if (hasAny && endMark !== undefined) {
    throw new TypeError("Failed to execute 'measure': If a non-empty PerformanceMeasureOptions object was passed, |end_mark| must not be passed.");
  }

  if (options.duration !== undefined && options.start === undefined && options.end === undefined) {
    throw new TypeError("Failed to execute 'measure': If duration is specified, start or end must be specified too.");
  }

  if (options.start !== undefined && options.end !== undefined && options.duration !== undefined) {
    throw new TypeError("Failed to execute 'measure': start, end and duration must not all be specified.");
  }
}

function byStartTime(entries: readonly CrPerformanceEntry[]): CrPerformanceEntry[] {
  return entries.slice().sort((first, second) => first.startTime - second.startTime);
}

function missingMark(mark: string): CrDOMException {
  return new CrDOMException(`Failed to execute 'measure' on 'Performance': The mark '${mark}' does not exist.`, "SyntaxError");
}

export class Timeline {
  private entries: CrPerformanceEntry[] = [];

  constructor(private readonly now: () => number) {}

  mark(name: string, options?: CrMarkOptions): CrPerformanceMark {
    const entry = new CrPerformanceMark(name, {
      startTime: options?.startTime === undefined ? this.now() : options.startTime,
      detail: options?.detail,
    });
    this.entries.push(entry);

    return entry;
  }

  measure(name: string, startOrOptions?: string | CrMeasureOptions, endMark?: string): CrPerformanceMeasure {
    const options = measureOptionsOf(startOrOptions);
    if (options) validateMeasureOptions(options, endMark);

    const end = this.endTime(options, endMark);
    const start = this.startTime(options, startOrOptions, end);
    const entry = new CrPerformanceMeasure(String(name), start, end - start, clonedDetail(options?.detail));
    this.entries.push(entry);

    return entry;
  }

  getEntries(): CrPerformanceEntry[] {
    return byStartTime(this.entries);
  }

  getEntriesByName(name: string, type?: string): CrPerformanceEntry[] {
    const wanted = String(name);

    return byStartTime(this.entries.filter((entry) => entry.name === wanted && (type === undefined || entry.entryType === type)));
  }

  getEntriesByType(type: string): CrPerformanceEntry[] {
    const wanted = String(type);

    return byStartTime(this.entries.filter((entry) => entry.entryType === wanted));
  }

  clear(type: string, name?: string): void {
    this.entries = this.entries.filter((entry) => entry.entryType !== type || (name !== undefined && entry.name !== String(name)));
  }

  private endTime(options: CrMeasureOptions | undefined, endMark: string | undefined): number {
    if (endMark !== undefined) return this.timestamp(endMark);

    if (options?.end !== undefined) return this.timestamp(options.end);

    if (options?.start !== undefined && options.duration !== undefined) {
      return this.timestamp(options.start) + this.timestamp(options.duration);
    }

    return this.now();
  }

  private startTime(options: CrMeasureOptions | undefined, startOrOptions: unknown, end: number): number {
    if (options?.start !== undefined) return this.timestamp(options.start);

    if (options?.duration !== undefined && options.end !== undefined) return end - this.timestamp(options.duration);

    if (typeof startOrOptions === "string") return this.timestamp(startOrOptions);

    return 0;
  }

  private timestamp(mark: string | number): number {
    if (typeof mark === "number") {
      if (mark < 0) throw new TypeError(`'${mark}' cannot be negative.`);

      return mark;
    }

    for (let i = this.entries.length - 1; i >= 0; i--) {
      const entry = this.entries[i];
      if (entry.entryType === "mark" && entry.name === mark) return entry.startTime;
    }

    throw missingMark(mark);
  }
}
