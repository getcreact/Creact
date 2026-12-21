import {ADD_ABORT_ALGORITHM} from "./abort-algorithm.js";
import {abortSignal, markAborted, signalStates, stateOf} from "./abort-signal-state.js";
import {CrDOMException} from "./dom-exception.js";
import {follow, syncSourceRetention} from "./abort-dependents.js";
import type {CrEvent} from "./event.js";
import defineEventHandler from "./event-handler.js";
import {CrEventTarget} from "./event-target.js";
import type {CrEventCallback, CrListenerOptions} from "./types.js";
import {defineTag} from "./webidl/define.js";

const CONSTRUCT = Symbol("creact.abortSignal.construct");

export function createSignal(): CrAbortSignal {
  return new CrAbortSignal(CONSTRUCT);
}

export class CrAbortSignal extends CrEventTarget {
  declare onabort: ((event: CrEvent) => unknown) | null;

  constructor(token?: unknown) {
    if (token !== CONSTRUCT) throw new TypeError("Illegal constructor");

    super();
    signalStates.set(this, {
      aborted: false,
      reason: undefined,
      algorithms: new Set(),
      dependent: false,
      sources: [],
      foreignSources: [],
      dependents: new Set(),
      observedDependents: new Set(),
    });
  }

  static abort(reason?: unknown): CrAbortSignal {
    const signal = createSignal();
    markAborted(stateOf(signal), reason);

    return signal;
  }

  static timeout(milliseconds: number): CrAbortSignal {
    const delay = Number(milliseconds);
    if (!Number.isFinite(delay) || delay < 0) {
      throw new TypeError("Failed to execute 'timeout' on 'AbortSignal': Value is outside the 'unsigned long long' value range.");
    }

    const signal = createSignal();
    const globals = globalThis as {setTimeout?: (callback: () => void, delay: number) => unknown};
    globals.setTimeout?.(() => {
      abortSignal(signal, new CrDOMException("signal timed out", "TimeoutError"));
    }, delay);

    return signal;
  }

  static any(signals: Iterable<CrAbortSignal>): CrAbortSignal {
    const list = Array.from(signals);
    const result = createSignal();
    const state = stateOf(result);
    for (const source of list) {
      if ((source as {aborted?: boolean}).aborted) {
        state.aborted = true;
        state.reason = (source as {reason?: unknown}).reason;

        return result;
      }
    }

    state.dependent = true;
    for (const source of list) follow(result, state, source);

    return result;
  }

  get aborted(): boolean {
    return stateOf(this).aborted;
  }

  get reason(): unknown {
    return stateOf(this).reason;
  }

  throwIfAborted(): void {
    const state = stateOf(this);
    if (state.aborted) throw state.reason;
  }

  override addEventListener(type: string, callback: CrEventCallback | null | undefined, options?: boolean | CrListenerOptions): void {
    super.addEventListener(type, callback, options);
    syncSourceRetention(this);
  }

  override removeEventListener(type: string, callback: CrEventCallback | null | undefined, options?: boolean | CrListenerOptions): void {
    super.removeEventListener(type, callback, options);
    syncSourceRetention(this);
  }

  [ADD_ABORT_ALGORITHM](algorithm: () => void): void {
    const state = stateOf(this);
    if (state.aborted) return;

    state.algorithms.add(algorithm);
    syncSourceRetention(this);
  }
}

defineTag(CrAbortSignal.prototype, "AbortSignal");
defineEventHandler(CrAbortSignal.prototype, "abort");

export function removeAbortAlgorithm(signal: CrAbortSignal, algorithm: () => void): void {
  if (signalStates.get(signal)?.algorithms.delete(algorithm)) syncSourceRetention(signal);
}

export function retainedDependentCount(source: CrAbortSignal): number {
  return stateOf(source).observedDependents.size;
}
