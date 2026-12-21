import {describe, expect, test} from "bun:test";

import {callableWithoutNew, defineMethod, defineIntlTag, receiverSlots} from "../src/globals/intl/define.js";

describe("receiverSlots", () => {
  const slots = new WeakMap<object, {id: number}>();
  const known = {};
  slots.set(known, {id: 1});

  test("returns the slots of a known object", () => {
    expect(receiverSlots(slots, known, "m")).toEqual({id: 1});
  });

  test("a non-object throws an incompatible receiver error", () => {
    expect(() => receiverSlots(slots, 1, "m")).toThrow(new TypeError("Method m called on incompatible receiver"));
  });

  test("an unknown object throws a TypeError", () => {
    expect(() => receiverSlots(slots, {}, "m")).toThrow(TypeError);
  });
});

describe("callableWithoutNew", () => {
  class Formatter {
    constructor(readonly value: number) {}
  }
  const CallableFormatter = callableWithoutNew(Formatter);

  test("calling without new constructs an instance", () => {
    const formatter = (CallableFormatter as unknown as (value: number) => Formatter)(3);

    expect(formatter).toBeInstanceOf(CallableFormatter);
    expect(formatter.value).toBe(3);
  });

  test("instances point back at the wrapper", () => {
    const formatter = new CallableFormatter(1);

    expect(formatter).toBeInstanceOf(Formatter);
    expect(formatter.constructor).toBe(CallableFormatter);
    expect(CallableFormatter.prototype.constructor).toBe(CallableFormatter);
  });
});

describe("defineMethod", () => {
  const target = {};
  defineMethod(target, "format", () => "x");
  const descriptor = Object.getOwnPropertyDescriptor(target, "format");

  test("names the method after its key", () => {
    expect(descriptor?.value).toHaveProperty("name", "format");
  });

  test("installs it writable, configurable and non-enumerable", () => {
    expect(descriptor).toMatchObject({enumerable: false, writable: true, configurable: true});
  });
});

describe("defineIntlTag", () => {
  test("sets Symbol.toStringTag", () => {
    const target = {};
    defineIntlTag(target, "Intl.Formatter");

    expect(Object.prototype.toString.call(target)).toBe("[object Intl.Formatter]");
  });
});
