import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {CrCrypto, installCrypto} from "../src/globals/crypto.js";
import {CrDOMException} from "../src/globals/dom-exception.js";
import {installCountingRandomPlatform, removeRandomPlatform} from "./support/counting-random-platform.js";
import {thrown} from "./support/thrown.js";

const NOT_A_VIEW = "Failed to execute 'getRandomValues' on 'Crypto': parameter 1 is not of type 'ArrayBufferView'.";
const NOT_AN_INTEGER_ARRAY = "Failed to execute 'getRandomValues' on 'Crypto': The provided ArrayBufferView is not an integer array type.";

function expectDomException(error: Error, name: string, code: number): void {
  expect(error).toBeInstanceOf(CrDOMException);
  expect(error.name).toBe(name);
  expect((error as CrDOMException).code).toBe(code);
}

describe("CrCrypto.getRandomValues", () => {
  beforeEach(installCountingRandomPlatform);
  afterEach(removeRandomPlatform);

  test("returns the array it filled", () => {
    const array = new Uint32Array(4);
    expect(new CrCrypto().getRandomValues(array)).toBe(array);
    expect(Array.from(array)).toEqual([0x04030201, 0x08070605, 0x0c0b0a09, 0x100f0e0d]);
  });

  test.each([
    ["BigUint64Array", () => new BigUint64Array(2)],
    ["Uint8ClampedArray", () => new Uint8ClampedArray(4)],
  ] as [string, () => BigUint64Array | Uint8ClampedArray][])("fills every byte of a %s", (_, makeArray) => {
    const array = new CrCrypto().getRandomValues(makeArray());
    expect(new Uint8Array(array.buffer).every((byte) => byte !== 0)).toBe(true);
  });

  test("fills only the view's range of its buffer", () => {
    const buffer = new Uint8Array(32);
    new CrCrypto().getRandomValues(new Uint8Array(buffer.buffer, 8, 8));
    expect(Array.from(buffer)).toEqual([...Array(8).fill(0), 1, 2, 3, 4, 5, 6, 7, 8, ...Array(16).fill(0)]);
  });

  test("accepts 65536 bytes", () => {
    expect(new CrCrypto().getRandomValues(new Uint8Array(65536)).length).toBe(65536);
  });

  test("rejects more than 65536 bytes with a QuotaExceededError naming the size", () => {
    const error = thrown(() => new CrCrypto().getRandomValues(new Uint16Array(32769)));
    expectDomException(error, "QuotaExceededError", 22);
    expect(error.message).toContain("byte length (65538) exceeds");
  });

  test.each([
    ["a Float32Array", new Float32Array(2)],
    ["a Float64Array", new Float64Array(2)],
    ["a DataView", new DataView(new ArrayBuffer(4))],
  ] as [string, ArrayBufferView][])("rejects %s with a TypeMismatchError", (_, view) => {
    const error = thrown(() => new CrCrypto().getRandomValues(view as Uint8Array));
    expectDomException(error, "TypeMismatchError", 17);
    expect(error.message).toBe(NOT_AN_INTEGER_ARRAY);
  });

  test.each([null, undefined, [1, 2], new ArrayBuffer(4), "text", 5])("rejects %p with a plain TypeError", (value) => {
    const error = thrown(() => new CrCrypto().getRandomValues(value as unknown as Uint8Array));
    expect(error).toBeInstanceOf(TypeError);
    expect(error).not.toBeInstanceOf(CrDOMException);
    expect(error.message).toBe(NOT_A_VIEW);
  });

  test("throws an OperationError once the host source is gone", () => {
    const crypto = new CrCrypto();
    removeRandomPlatform();
    expectDomException(
      thrown(() => crypto.getRandomValues(new Uint8Array(4))),
      "OperationError",
      0,
    );
  });
});

describe("CrCrypto", () => {
  test("does not provide subtle", () => {
    expect(Reflect.get(new CrCrypto(), "subtle")).toBeUndefined();
  });

  test("reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrCrypto())).toBe("[object Crypto]");
  });
});

describe("installCrypto", () => {
  afterEach(removeRandomPlatform);

  test("installs crypto and Crypto when missing and the host has a random source", () => {
    installCountingRandomPlatform();
    const globals: Record<string, unknown> = {};
    installCrypto(globals);
    expect(globals.crypto).toBeInstanceOf(CrCrypto);
    expect(globals.Crypto).toBe(CrCrypto);
  });

  test("keeps an existing crypto that makes random values", () => {
    installCountingRandomPlatform();
    const existing = {getRandomValues: () => null};
    const globals: Record<string, unknown> = {crypto: existing};
    installCrypto(globals);
    expect(globals.crypto).toBe(existing);
  });

  test("replaces a crypto object that cannot make random values", () => {
    installCountingRandomPlatform();
    const globals: Record<string, unknown> = {crypto: {subtle: {}}};
    installCrypto(globals);
    expect(globals.crypto).toBeInstanceOf(CrCrypto);
    expect(globals.Crypto).toBe(CrCrypto);
  });

  test("installs nothing without a host random source", () => {
    const globals: Record<string, unknown> = {};
    installCrypto(globals);
    expect(globals).toEqual({});
  });

  test("names the installed class like the browser's", () => {
    installCountingRandomPlatform();
    installCrypto({});
    expect(CrCrypto.name).toBe(Crypto.name);
  });
});
