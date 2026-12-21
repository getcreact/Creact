export function defineHidden(target: object, key: PropertyKey, value: unknown): void {
  Object.defineProperty(target, key, {
    value,
    writable: true,
    configurable: true,
    enumerable: false,
  });
}

const PLATFORM_PROTOTYPES = new WeakSet<object>();

export function defineTag(target: object, tag: string): void {
  Object.defineProperty(target, Symbol.toStringTag, {value: tag, configurable: true});
  PLATFORM_PROTOTYPES.add(target);
}

export function isPlatformObject(value: object): boolean {
  for (let proto = Object.getPrototypeOf(value); proto; proto = Object.getPrototypeOf(proto)) {
    if (PLATFORM_PROTOTYPES.has(proto)) return true;
  }

  return false;
}

function setPublicName(fn: object, name: string): void {
  Object.defineProperty(fn, "name", {value: name, configurable: true});
}

export function installMissing(globals: object, members: Readonly<Record<string, unknown>>): void {
  const target = globals as Record<string, unknown>;
  for (const [name, value] of Object.entries(members)) {
    if (typeof value === "function") setPublicName(value, name);
    if (typeof target[name] !== "function") target[name] = value;
  }
}

export function defineReadonly(target: object, fields: Readonly<Record<string, unknown>>): void {
  for (const [key, value] of Object.entries(fields)) {
    Object.defineProperty(target, key, {value, enumerable: true, configurable: true});
  }
}

export function defineConstants(target: object, constants: Readonly<Record<string, number>>): void {
  for (const [key, value] of Object.entries(constants)) {
    Object.defineProperty(target, key, {value, enumerable: true});
  }
}
