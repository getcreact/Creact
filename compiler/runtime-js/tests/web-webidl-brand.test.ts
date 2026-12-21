import {describe, expect, test} from "bun:test";

import {BOXED, BUILTIN, brand, internalSlot, NO_BRAND} from "../src/globals/webidl/brand.js";
import {thrown} from "./support/thrown.js";

const BOXES: [string, object][] = [
  ["Number", Object(1)],
  ["String", Object("s")],
  ["Boolean", Object(true)],
  ["BigInt", Object(1n)],
  ["Symbol", Object(Symbol.iterator)],
];

describe("brand", () => {
  test.each([
    ["Set size", () => brand(BUILTIN.setSize, new Set([1, 2])), 2],
    ["Map size", () => brand(BUILTIN.mapSize, new Map([[1, 2]])), 1],
    ["Date time", () => brand(BUILTIN.dateTime, new Date(5)), 5],
    ["ArrayBuffer length", () => brand(BUILTIN.bufferLength, new ArrayBuffer(3)), 3],
    ["typed array tag", () => brand(BUILTIN.typedTag, new Uint16Array(1)), "Uint16Array"],
    ["WeakMap has", () => brand(BUILTIN.weakMapHas, new WeakMap(), {}), false],
  ] as [string, () => unknown, unknown][])("returns the %s for the real thing", (_, read, value) => {
    expect(read()).toBe(value);
  });

  test.each([
    ["a Set look-alike", () => brand(BUILTIN.setSize, Object.create(Set.prototype) as object)],
    ["a Date look-alike", () => brand(BUILTIN.dateTime, {getTime: () => 1})],
    ["a view instead of a buffer", () => brand(BUILTIN.bufferLength, new Uint8Array(1))],
    ["a missing getter", () => brand(undefined, new Set())],
  ] as [string, () => unknown][])("returns NO_BRAND for %s", (_, read) => {
    expect(read()).toBe(NO_BRAND);
  });

  test("BOXED lists the boxed primitive types in order", () => {
    expect(BOXED.map(([name]) => name)).toEqual(BOXES.map(([name]) => name));
  });

  test.each(BOXED.map(([name, unbox]): [string, typeof unbox] => [name, unbox]))("the %s unboxer accepts only its own boxed type", (name, unbox) => {
    const accepted = BOXES.filter(([, box]) => brand(unbox, box) !== NO_BRAND).map(([boxName]) => boxName);
    expect(accepted).toEqual([name]);
  });
});

describe("internalSlot", () => {
  const slots = new WeakMap<object, {id: number}>();
  const known = {};
  slots.set(known, {id: 1});

  test("returns the slot of a known object", () => {
    expect(internalSlot(slots, known).id).toBe(1);
  });

  test.each([
    ["an unknown object", {}],
    ["a primitive", 5],
    ["undefined", undefined],
  ] as [string, unknown][])("throws an Illegal invocation TypeError for %s", (_, value) => {
    const error = thrown(() => internalSlot(slots, value));
    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toBe("Illegal invocation");
  });

  test("names the expected kind in the message", () => {
    expect(thrown(() => internalSlot(slots, {}, "a Blob")).message).toBe("Illegal invocation: not a Blob");
  });
});
