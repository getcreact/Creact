import {installMissing} from "./webidl/define.js";
import {createLocalStorage} from "./storage/local-storage.js";
import {CrStorage, createStorage} from "./storage/web-storage.js";

function isMissing(globals: Record<string, unknown>, name: string): boolean {
  try {
    return globals[name] === undefined || globals[name] === null;
  } catch {
    return false;
  }
}

export function installStorage(globals: object): void {
  const target = globals as Record<string, unknown>;
  if (isMissing(target, "localStorage")) target.localStorage = createLocalStorage();
  if (isMissing(target, "sessionStorage")) target.sessionStorage = createStorage();
  installMissing(globals, {Storage: CrStorage});
}
