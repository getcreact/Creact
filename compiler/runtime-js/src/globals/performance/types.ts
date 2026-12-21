export interface CrMarkOptions {
  readonly startTime?: number;
  readonly detail?: unknown;
}

export interface CrMeasureOptions {
  readonly start?: string | number;
  readonly end?: string | number;
  readonly duration?: number;
  readonly detail?: unknown;
}
