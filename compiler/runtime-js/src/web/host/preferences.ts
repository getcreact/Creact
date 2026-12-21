import type {CrDomWindow} from "../types.js";
import {storageGet, storageSet} from "./storage.js";
import type {CrPreference} from "./types.js";
import {queryParam, replaceQueryParam} from "./url.js";

export function readPreference<T>(window: CrDomWindow, preference: CrPreference<T>): T | null {
  const fromUrl = preference.parse(queryParam(window.location?.search ?? "", preference.param));

  return fromUrl ?? preference.parse(storageGet(window, preference.storageKey));
}

function replaceUrlParam(window: CrDomWindow, name: string, value: string): void {
  const href = window.location?.href;
  if (!href || !window.history) return;

  try {
    window.history.replaceState(null, "", replaceQueryParam(href, name, value));
  } catch {
    return;
  }
}

export function savePreference<T>(window: CrDomWindow, preference: CrPreference<T>, text: string): void {
  storageSet(window, preference.storageKey, text);
  replaceUrlParam(window, preference.param, text);
}
