import {useSyncExternalStore} from "react";
import {subscribeVars} from "../reconciler/style/invalidation.js";
import {normalizeVars, writeVars} from "./write-vars.js";

export interface CrSetVarsOptions {
  replace?: boolean;
}

let snapshot: Record<string, string> | null = null;
const listeners = new Set<() => void>();

subscribeVars(() => {
  snapshot = null;
  for (const listener of Array.from(listeners)) listener();
});

function subscribe(listener: () => void): () => void {
  listeners.add(listener);

  return () => {
    listeners.delete(listener);
  };
}

function readSnapshot(): Record<string, string> {
  if (snapshot === null) snapshot = {...globalThis.__cr_vars};

  return snapshot;
}

export function setCreactVars(vars: Readonly<Record<string, string | number>>, options: CrSetVarsOptions = {}): void {
  const normalized = normalizeVars(vars);
  const replace = options.replace === true;
  const engine = globalThis.__cr_engine;

  if (engine && typeof engine.setVars === "function") {
    engine.setVars(JSON.stringify(normalized), replace);

    return;
  }

  writeVars(normalized, replace);
}

export function useCreactVars(): Record<string, string> {
  return useSyncExternalStore(subscribe, readSnapshot, readSnapshot);
}
