import {platformShim} from "../platform-shim.js";
import {createStorage, type CrStorage} from "./web-storage.js";

export function parseSnapshot(json: string | null): Map<string, string> {
  const items = new Map<string, string>();
  if (json === null) return items;

  let parsed: unknown;
  try {
    parsed = JSON.parse(json);
  } catch {
    return items;
  }

  if (parsed === null || typeof parsed !== "object" || Array.isArray(parsed)) return items;

  for (const [key, value] of Object.entries(parsed as Record<string, unknown>)) {
    if (typeof value === "string") items.set(key, value);
  }

  return items;
}

export function createLocalStorage(): CrStorage {
  let items: Map<string, string> | null = null;
  let pending = false;
  let warned = false;
  const save = (): void => {
    pending = false;
    const shim = platformShim();
    if (shim && items) shim.storageSave(JSON.stringify(Object.fromEntries(items)));
  };
  const changed = (): void => {
    if (!platformShim()?.storagePersistent()) {
      if (!warned) console.warn("localStorage is not persisted: the host set no storage_dir");
      warned = true;

      return;
    }

    if (pending) return;

    pending = true;
    Promise.resolve().then(save);
  };
  const load = (): Map<string, string> => {
    items = parseSnapshot(platformShim()?.storageLoad() ?? null);

    return items;
  };

  return createStorage(load, changed);
}
