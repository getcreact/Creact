export type ConsoleCall = [level: string, args: unknown[]];

export type ConsoleMethod = (...args: unknown[]) => void;

export interface ConsoleHost {
  console?: Record<string | symbol, unknown>;
}

export interface RecordedConsole {
  host: {console: Record<string | symbol, unknown>; performance: {now: () => number}};
  calls: ConsoleCall[];
  clock: {t: number};
}

export function recordingConsole(levels: readonly string[] = ["log", "info", "warn", "error", "debug"]): RecordedConsole {
  const calls: ConsoleCall[] = [];
  const clock = {t: 0};
  const console: Record<string, unknown> = {};
  for (const level of levels) console[level] = (...args: unknown[]) => calls.push([level, args]);

  return {host: {console, performance: {now: () => clock.t}}, calls, clock};
}

export function consoleMethod(host: ConsoleHost, name: string): ConsoleMethod {
  return host.console?.[name] as ConsoleMethod;
}

export function loggedText(calls: readonly ConsoleCall[], index: number): string {
  return String(calls[index]?.[1][0]);
}
