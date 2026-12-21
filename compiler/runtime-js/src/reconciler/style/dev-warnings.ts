export enum DevWarningKind {
  InlineStyle = "inline-style",
  EventHandler = "event-handler",
  ElementProp = "element-prop",
}

export interface CrDevWarning {
  readonly key: string;
  readonly kind: DevWarningKind;
  readonly message: string;
}

type CrListener = () => void;

declare const process: {env: {NODE_ENV?: string}};

const MAX_WARNINGS = 500;

const seen = new Set<string>();

const listeners = new Set<CrListener>();

let warnings: readonly CrDevWarning[] = [];

function nodeEnv(): string | undefined {
  try {
    return process.env.NODE_ENV;
  } catch {
    return undefined;
  }
}

export function isDevBuild(): boolean {
  return nodeEnv() !== "production";
}

export function isTestRun(): boolean {
  return nodeEnv() === "test";
}

function notify(): void {
  for (const listener of listeners) listener();
}

export function devWarnOnce(key: string, kind: DevWarningKind, message: string): void {
  if (!isDevBuild() || seen.has(key)) return;

  seen.add(key);
  console.warn(`creact: ${message}`);
  if (warnings.length >= MAX_WARNINGS) return;

  warnings = [...warnings, {key, kind, message}];
  notify();
}

export function devWarnings(): readonly CrDevWarning[] {
  return warnings;
}

export function subscribeDevWarnings(listener: CrListener): () => void {
  listeners.add(listener);

  return () => {
    listeners.delete(listener);
  };
}

export function clearDevWarnings(): void {
  seen.clear();
  warnings = [];
  notify();
}
