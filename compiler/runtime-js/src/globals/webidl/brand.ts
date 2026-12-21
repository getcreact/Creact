import type {CrAnyFn} from "../types.js";

export function internalSlot<T>(slots: WeakMap<object, T>, value: unknown, what?: string): T {
  const slot = slots.get(value as object);
  if (slot === undefined) throw new TypeError(what === undefined ? "Illegal invocation" : `Illegal invocation: not ${what}`);

  return slot;
}

export const NO_BRAND = Symbol("no-brand");

export function brand(fn: CrAnyFn | undefined, value: object, arg?: unknown): unknown {
  if (fn === undefined) return NO_BRAND;

  try {
    return fn.call(value, arg);
  } catch {
    return NO_BRAND;
  }
}

function accessor(proto: object, key: PropertyKey): CrAnyFn | undefined {
  return Object.getOwnPropertyDescriptor(proto, key)?.get as CrAnyFn | undefined;
}

function method(fn: unknown): CrAnyFn {
  return fn as CrAnyFn;
}

const TYPED_ARRAY_PROTO = Object.getPrototypeOf(Uint8Array.prototype) as object;
const SHARED_BUFFER = (globalThis as {SharedArrayBuffer?: {prototype: object}}).SharedArrayBuffer;

export const BUILTIN = {
  setSize: accessor(Set.prototype, "size"),
  setValues: method(Set.prototype.values),
  mapSize: accessor(Map.prototype, "size"),
  mapEntries: method(Map.prototype.entries),
  regexpGlobal: accessor(RegExp.prototype, "global"),
  bufferLength: accessor(ArrayBuffer.prototype, "byteLength"),
  sharedBufferLength: SHARED_BUFFER ? accessor(SHARED_BUFFER.prototype, "byteLength") : undefined,
  viewLength: accessor(DataView.prototype, "byteLength"),
  typedTag: accessor(TYPED_ARRAY_PROTO, Symbol.toStringTag),
  typedLength: accessor(TYPED_ARRAY_PROTO, "length"),
  dateTime: method(Date.prototype.getTime),
  weakMapHas: method(WeakMap.prototype.has),
  weakSetHas: method(WeakSet.prototype.has),
} as const;

export const BOXED: ReadonlyArray<readonly [string, CrAnyFn]> = [
  ["Number", method(Number.prototype.valueOf)],
  ["String", method(String.prototype.valueOf)],
  ["Boolean", method(Boolean.prototype.valueOf)],
  ["BigInt", method(BigInt.prototype.valueOf)],
  ["Symbol", method(Symbol.prototype.valueOf)],
];
