import {describe, expect, test} from "bun:test";

import {CrDOMException} from "../src/globals/dom-exception.js";
import {STORAGE_QUOTA} from "../src/globals/storage/area.js";
import {CrStorage, createStorage} from "../src/globals/storage/web-storage.js";
import {thrown} from "./support/thrown.js";

type CrNamedStorage = CrStorage & Record<string, unknown>;

function storageWith(entries: Record<string, string>): CrNamedStorage {
  const storage = createStorage() as CrNamedStorage;
  for (const [key, value] of Object.entries(entries)) storage.setItem(key, value);

  return storage;
}

describe("Storage items", () => {
  test("a new storage is empty", () => {
    const storage = createStorage();

    expect([storage.length, storage.getItem("a")]).toEqual([0, null]);
  });

  test("setItem stores the value as a string", () => {
    const storage = createStorage();

    storage.setItem("b", 2 as unknown as string);

    expect(storage.getItem("b")).toBe("2");
  });

  test("key follows insertion order and is null past the end", () => {
    const storage = storageWith({a: "1", b: "2"});

    expect([storage.length, storage.key(0), storage.key(1), storage.key(2)]).toEqual([2, "a", "b", null]);
  });

  test("removeItem drops one item", () => {
    const storage = storageWith({a: "1", b: "2"});

    storage.removeItem("a");

    expect([storage.getItem("a"), storage.length]).toEqual([null, 1]);
  });

  test("clear drops every item", () => {
    const storage = storageWith({a: "1", b: "2"});

    storage.clear();

    expect(storage.length).toBe(0);
  });

  test("keys and values are coerced with String()", () => {
    const storage = createStorage();

    storage.setItem(null as unknown as string, {toString: () => "obj"} as unknown as string);
    storage.setItem("u", undefined as unknown as string);

    expect([storage.getItem("null"), storage.getItem("u")]).toEqual(["obj", "undefined"]);
  });

  test("missing arguments throw TypeError", () => {
    const storage = createStorage() as unknown as {getItem(): unknown; setItem(key: string): unknown};

    expect(() => storage.getItem()).toThrow(TypeError);
    expect(() => storage.setItem("a")).toThrow(TypeError);
  });
});

describe("Storage named properties", () => {
  test("assigning a property stores a string item", () => {
    const storage = createStorage() as CrNamedStorage;

    storage.theme = "dark";
    storage.n = 1;

    expect([storage.getItem("theme"), storage.n]).toEqual(["dark", "1"]);
  });

  test("an item reads as a property", () => {
    const storage = storageWith({count: "3"});

    expect(storage.count).toBe("3");
  });

  test("in reports whether an item exists", () => {
    const storage = storageWith({count: "3"});

    expect(["count" in storage, "missing" in storage]).toEqual([true, false]);
  });

  test("a missing item reads as undefined", () => {
    expect((createStorage() as CrNamedStorage).missing).toBeUndefined();
  });

  test("delete removes the item", () => {
    const storage = storageWith({count: "3"});

    expect(delete storage.count).toBe(true);
    expect(storage.getItem("count")).toBeNull();
  });

  test("items enumerate as own keys, in JSON and in a spread", () => {
    const storage = storageWith({theme: "dark", n: "1"});

    expect(Object.keys(storage)).toEqual(["theme", "n"]);
    expect(JSON.stringify(storage)).toBe('{"theme":"dark","n":"1"}');
    expect({...storage}).toEqual({theme: "dark", n: "1"});
  });

  test("a prototype member wins over an item of the same name", () => {
    const storage = storageWith({getItem: "x"});

    expect(typeof storage.getItem).toBe("function");
  });

  test("assigning to a prototype member name still stores an item", () => {
    const storage = storageWith({getItem: "x"});

    (storage as unknown as Record<string, unknown>).length = 5;

    expect([storage.getItem("length"), storage.length]).toEqual(["5", 2]);
  });
});

describe("Storage identity", () => {
  test("is a Storage", () => {
    const storage = createStorage();

    expect(storage).toBeInstanceOf(CrStorage);
    expect(Object.prototype.toString.call(storage)).toBe("[object Storage]");
  });

  test("cannot be constructed directly", () => {
    expect(() => new CrStorage()).toThrow(TypeError);
  });
});

describe("Storage quota", () => {
  test("a write past 5 MiB of UTF-16 code units throws QuotaExceededError and stores nothing", () => {
    const storage = storageWith({k: "x".repeat(STORAGE_QUOTA - 1)});

    const error = thrown(() => storage.setItem("j", "x"));

    expect(error).toBeInstanceOf(CrDOMException);
    expect(error.name).toBe("QuotaExceededError");
    expect(storage.getItem("j")).toBeNull();
  });

  test("shrinking an item frees room for a new one", () => {
    const storage = storageWith({k: "x".repeat(STORAGE_QUOTA - 1)});

    storage.setItem("k", "y");
    storage.setItem("j", "x");

    expect(storage.length).toBe(2);
  });
});
