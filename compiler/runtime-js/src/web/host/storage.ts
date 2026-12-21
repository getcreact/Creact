import type {CrDomStorage, CrDomWindow} from "../types.js";

function storageOf(window: CrDomWindow): CrDomStorage | null {
  try {
    return window.localStorage ?? null;
  } catch {
    return null;
  }
}

export function storageGet(window: CrDomWindow, key: string): string | null {
  try {
    return storageOf(window)?.getItem(key) ?? null;
  } catch {
    return null;
  }
}

export function storageSet(window: CrDomWindow, key: string, value: string): void {
  try {
    storageOf(window)?.setItem(key, value);
  } catch {
    return;
  }
}
