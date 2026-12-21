import type {StorageArea} from "./area.js";
import type {CrStorage} from "./web-storage.js";

function isItemName(target: object, property: string | symbol): property is string {
  return typeof property === "string" && !(property in target);
}

function getItem(area: StorageArea, target: CrStorage, property: string | symbol): unknown {
  return isItemName(target, property) ? area.map().get(property) : Reflect.get(target, property, target);
}

function setItem(area: StorageArea, target: CrStorage, property: string | symbol, value: unknown): boolean {
  if (typeof property === "symbol") return Reflect.set(target, property, value, target);

  area.set(property, String(value));

  return true;
}

function hasItem(area: StorageArea, target: CrStorage, property: string | symbol): boolean {
  return (typeof property === "string" && area.map().has(property)) || Reflect.has(target, property);
}

function removeItem(area: StorageArea, target: CrStorage, property: string | symbol): boolean {
  if (!isItemName(target, property)) return Reflect.deleteProperty(target, property);

  area.remove(property);

  return true;
}

function itemDescriptor(area: StorageArea, target: CrStorage, property: string | symbol): PropertyDescriptor | undefined {
  const value = isItemName(target, property) ? area.map().get(property) : undefined;
  if (value === undefined) return Reflect.getOwnPropertyDescriptor(target, property);

  return {value, writable: true, enumerable: true, configurable: true};
}

function defineItem(area: StorageArea, target: CrStorage, property: string | symbol, descriptor: PropertyDescriptor): boolean {
  if (typeof property === "symbol" || !("value" in descriptor)) return Reflect.defineProperty(target, property, descriptor);

  area.set(property, String(descriptor.value));

  return true;
}

export function itemTraps(area: StorageArea): ProxyHandler<CrStorage> {
  return {
    get: (target, property) => getItem(area, target, property),
    set: (target, property, value) => setItem(area, target, property, value),
    has: (target, property) => hasItem(area, target, property),
    deleteProperty: (target, property) => removeItem(area, target, property),
    ownKeys: (target) => [...area.map().keys(), ...Reflect.ownKeys(target)],
    getOwnPropertyDescriptor: (target, property) => itemDescriptor(area, target, property),
    defineProperty: (target, property, descriptor) => defineItem(area, target, property, descriptor),
  };
}
