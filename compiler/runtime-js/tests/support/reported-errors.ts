import {afterEach, beforeEach} from "bun:test";

const scope = globalThis as {reportError?: unknown};

export function collectReportedErrors(): unknown[] {
  const reported: unknown[] = [];
  let saved: unknown;

  beforeEach(() => {
    reported.length = 0;
    saved = scope.reportError;
    scope.reportError = (error: unknown) => reported.push(error);
  });

  afterEach(() => {
    scope.reportError = saved;
  });

  return reported;
}

export function withoutReportError(run: () => void): void {
  const saved = scope.reportError;
  scope.reportError = undefined;
  try {
    run();
  } finally {
    scope.reportError = saved;
  }
}
