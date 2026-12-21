import {executing, requireArgs} from "../webidl/args.js";
import {internalSlot} from "../webidl/brand.js";
import {defineTag} from "../webidl/define.js";
import {StorageArea} from "./area.js";
import {itemTraps} from "./item-traps.js";

const CONSTRUCT = Symbol("CrStorage.construct");

const areas = new WeakMap<object, StorageArea>();

function areaOf(storage: unknown): StorageArea {
  return internalSlot(areas, storage);
}

function requireStorageArgs(method: string, got: number, want = 1): void {
  requireArgs(executing(method, "Storage"), got, want);
}

export class CrStorage {
  constructor(token?: unknown) {
    if (token !== CONSTRUCT) throw new TypeError("Illegal constructor");
  }

  get length(): number {
    return areaOf(this).map().size;
  }

  key(...args: [index: number]): string | null {
    requireStorageArgs("key", args.length);
    const wanted = Number(args[0]) >>> 0;
    let position = 0;
    for (const key of areaOf(this).map().keys()) if (position++ === wanted) return key;

    return null;
  }

  getItem(...args: [key: string]): string | null {
    requireStorageArgs("getItem", args.length);

    return areaOf(this).map().get(String(args[0])) ?? null;
  }

  setItem(...args: [key: string, value: string]): void {
    const [key, value] = args;
    requireStorageArgs("setItem", args.length, 2);
    areaOf(this).set(String(key), String(value));
  }

  removeItem(...args: [key: string]): void {
    requireStorageArgs("removeItem", args.length);
    areaOf(this).remove(String(args[0]));
  }

  clear(): void {
    areaOf(this).clear();
  }
}

defineTag(CrStorage.prototype, "Storage");

export function createStorage(load: () => Map<string, string> = () => new Map(), changed: () => void = () => {}): CrStorage {
  const area = new StorageArea(load, changed);
  const target = new CrStorage(CONSTRUCT);
  const proxy = new Proxy(target, itemTraps(area));
  areas.set(target, area);
  areas.set(proxy, area);

  return proxy;
}
