import {watchSignal} from "./abort-algorithm.js";
import type {CrAbortSignal} from "./abort-signal.js";
import {abortSignal, signalStates, stateOf} from "./abort-signal-state.js";
import {hasListeners} from "./event-target.js";
import type {CrSignalState, CrWeakReference} from "./types.js";

type CrWeakReferenceConstructor = new <T extends object>(value: T) => CrWeakReference<T>;

const NativeWeakRef = (globalThis as {WeakRef?: CrWeakReferenceConstructor}).WeakRef;

function weakReference(signal: CrAbortSignal): CrWeakReference<CrAbortSignal> {
  return NativeWeakRef ? new NativeWeakRef(signal) : {deref: () => signal};
}

function isObserved(signal: CrAbortSignal, state: CrSignalState): boolean {
  return state.algorithms.size > 0 || hasListeners(signal, "abort");
}

export function syncSourceRetention(signal: CrAbortSignal): void {
  const state = stateOf(signal);
  if (state.aborted || state.sources.length === 0) return;

  const observed = isObserved(signal, state);
  for (const source of state.sources) {
    const retained = stateOf(source).observedDependents;
    if (observed) retained.add(signal);
    else retained.delete(signal);
  }
}

function followForeign(result: CrAbortSignal, resultState: CrSignalState, source: object): void {
  if (resultState.foreignSources.includes(source)) return;

  resultState.foreignSources.push(source);
  watchSignal(source, () => abortSignal(result, (source as {reason?: unknown}).reason));
}

export function follow(result: CrAbortSignal, resultState: CrSignalState, source: unknown): void {
  const sourceState = signalStates.get(source as object);
  if (!sourceState) {
    followForeign(result, resultState, source as object);

    return;
  }

  for (const foreign of sourceState.foreignSources) followForeign(result, resultState, foreign);

  const roots = sourceState.dependent ? sourceState.sources : [source as CrAbortSignal];
  for (const root of roots) {
    if (resultState.sources.includes(root)) continue;

    resultState.sources.push(root);
    const dependents = stateOf(root).dependents;
    for (const ref of dependents) if (!ref.deref()) dependents.delete(ref);
    dependents.add(weakReference(result));
  }
}
