import {CrDOMException} from "./dom-exception.js";
import {CrEvent} from "./event.js";
import type {CrAbortSignal} from "./abort-signal.js";
import type {CrSignalState} from "./types.js";
import {internalSlot} from "./webidl/brand.js";

export const signalStates = new WeakMap<object, CrSignalState>();

export function stateOf(signal: unknown): CrSignalState {
  return internalSlot(signalStates, signal, "an AbortSignal");
}

export function markAborted(state: CrSignalState, reason: unknown): void {
  state.aborted = true;
  state.reason = reason === undefined ? new CrDOMException("signal is aborted without reason", "AbortError") : reason;
}

function runAbortSteps(signal: CrAbortSignal, state: CrSignalState): void {
  const algorithms = Array.from(state.algorithms);
  state.algorithms.clear();
  for (const algorithm of algorithms) {
    try {
      algorithm();
    } catch (error) {
      (globalThis as {console?: {error?: (...args: unknown[]) => void}}).console?.error?.(error);
    }
  }
  signal.dispatchEvent(new CrEvent("abort"));
}

export function abortSignal(signal: CrAbortSignal, reason: unknown): void {
  const state = stateOf(signal);
  if (state.aborted) return;

  markAborted(state, reason);
  const toAbort: CrAbortSignal[] = [];
  for (const ref of state.dependents) {
    const dependent = ref.deref();
    const dependentState = dependent && signalStates.get(dependent);
    if (!dependent || !dependentState || dependentState.aborted) continue;

    markAborted(dependentState, state.reason);
    toAbort.push(dependent);
  }
  state.dependents.clear();
  state.observedDependents.clear();
  runAbortSteps(signal, state);
  for (const dependent of toAbort) runAbortSteps(dependent, stateOf(dependent));
}
