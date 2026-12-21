import {crStructuredClone} from "../structured-clone.js";
import performanceNow from "../webidl/clock.js";
import type {CrMarkOptions} from "./types.js";

export class CrPerformanceEntry {
  readonly name: string;
  readonly entryType: string;
  readonly startTime: number;
  readonly duration: number;

  constructor(name: string, entryType: string, startTime: number, duration: number) {
    this.name = name;
    this.entryType = entryType;
    this.startTime = startTime;
    this.duration = duration;
  }

  toJSON(): Record<string, unknown> {
    return {
      name: this.name,
      entryType: this.entryType,
      startTime: this.startTime,
      duration: this.duration,
    };
  }
}

export function clonedDetail(detail: unknown): unknown {
  return detail === undefined ? null : crStructuredClone(detail);
}

export class CrPerformanceMark extends CrPerformanceEntry {
  readonly detail: unknown;

  constructor(...args: [name: string, options?: CrMarkOptions]) {
    if (args.length < 1) throw new TypeError("Failed to construct 'PerformanceMark': 1 argument required.");

    const [name, options] = args;
    const startTime = options?.startTime === undefined ? performanceNow() : Number(options.startTime);
    if (startTime < 0 || Number.isNaN(startTime)) {
      throw new TypeError(`Failed to construct 'PerformanceMark': '${name}' cannot have a negative start time.`);
    }

    super(String(name), "mark", startTime, 0);
    this.detail = clonedDetail(options?.detail);
  }

  toJSON(): Record<string, unknown> {
    return {...super.toJSON(), detail: this.detail};
  }
}

export class CrPerformanceMeasure extends CrPerformanceEntry {
  readonly detail: unknown;

  constructor(name: string, startTime: number, duration: number, detail: unknown) {
    super(name, "measure", startTime, duration);
    this.detail = detail;
  }

  toJSON(): Record<string, unknown> {
    return {...super.toJSON(), detail: this.detail};
  }
}
