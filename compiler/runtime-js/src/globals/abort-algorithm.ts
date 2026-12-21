export const ADD_ABORT_ALGORITHM: unique symbol = Symbol.for("creact.abortSignal.addAlgorithm");

interface CrWatchableSignal {
  addEventListener?: (type: string, callback: () => void, options: object) => void;
  [ADD_ABORT_ALGORITHM]?: (algorithm: () => void) => void;
}

export function watchSignal(signal: unknown, onAbort: () => void): void {
  const watchable = signal as CrWatchableSignal;
  if (typeof watchable[ADD_ABORT_ALGORITHM] === "function") watchable[ADD_ABORT_ALGORITHM](onAbort);
  else watchable.addEventListener?.("abort", onAbort, {once: true});
}
