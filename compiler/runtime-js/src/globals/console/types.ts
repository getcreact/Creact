export interface CrInspectOptions {
  depth?: number | null;
  breakLength?: number;
  compact?: number;
  showHidden?: boolean;
  sorted?: boolean;
  colors?: boolean;
  customInspect?: boolean;
  maxArrayLength?: number;
}

export interface CrInspectContext {
  readonly depth: number;
  readonly breakLength: number;
  readonly compact: number;
  readonly showHidden: boolean;
  readonly sorted: boolean;
  readonly customInspect: boolean;
  readonly maxArrayLength: number;
  readonly seen: object[];
  indentation: number;
  currentDepth: number;
  circular: Map<object, number> | undefined;
}

export type CrInspectKey = string | symbol;

export type CrInspectLayout = Pick<CrInspectContext, "breakLength" | "indentation">;

export type CrEntries =
  | {readonly kind: "none"}
  | {readonly kind: "weak"}
  | {readonly kind: "array"; readonly value: readonly unknown[]}
  | {
      readonly kind: "typedArray";
      readonly value: ArrayLike<number | bigint>;
      readonly length: number;
    }
  | {readonly kind: "set" | "map"; readonly value: object; readonly size: number}
  | {readonly kind: "arrayBuffer"; readonly value: ArrayBuffer};

export interface CrShape {
  readonly keys: readonly CrInspectKey[];
  readonly base: string;
  readonly braces: readonly [string, string];
  readonly entries: CrEntries;
}

export type CrLogLevel = "log" | "info" | "warn" | "error" | "debug";

export type CrConsoleObject = Record<string | symbol, unknown>;

export type CrEmit = (level: CrLogLevel, text: string) => void;

export type CrPrint = (level: CrLogLevel, args: readonly unknown[]) => void;

export interface CrConsoleState {
  indent: string;
  readonly counts: Map<string, number>;
  readonly timers: Map<string, number>;
}
