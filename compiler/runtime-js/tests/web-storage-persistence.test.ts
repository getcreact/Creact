import {afterEach, describe, expect, spyOn, test} from "bun:test";

import {installStorage} from "../src/globals/storage.js";
import {createLocalStorage, parseSnapshot} from "../src/globals/storage/local-storage.js";
import {CrStorage} from "../src/globals/storage/web-storage.js";
import {installFakePlatform, uninstallFakePlatform} from "./support/fake-platform.js";

async function microtasks(): Promise<void> {
  await Promise.resolve();
  await Promise.resolve();
}

describe("parseSnapshot", () => {
  test("keeps only string values", () => {
    expect([...parseSnapshot('{"a":"1","b":2,"c":null}')]).toEqual([["a", "1"]]);
  });

  test.each(["not json", "[1,2]", "null", null])("ignores %p", (snapshot) => {
    expect(parseSnapshot(snapshot).size).toBe(0);
  });
});

describe("localStorage", () => {
  afterEach(() => {
    uninstallFakePlatform();
  });

  test("loads the string items of the host snapshot", () => {
    installFakePlatform({storage: '{"a":"1","bad":3}'});
    const storage = createLocalStorage();

    expect([storage.getItem("a"), storage.getItem("bad")]).toEqual(["1", null]);
  });

  test("saves once per microtask, after the writes", async () => {
    const fake = installFakePlatform({storage: '{"a":"1"}'});
    const storage = createLocalStorage();
    storage.setItem("b", "2");
    storage.setItem("c", "3");
    storage.removeItem("a");

    expect(fake.saved).toEqual([]);
    await microtasks();
    expect(fake.saved).toEqual(['{"b":"2","c":"3"}']);
  });

  test("an unchanged write does not save again", async () => {
    const fake = installFakePlatform();
    const storage = createLocalStorage();
    storage.setItem("c", "3");
    await microtasks();

    storage.setItem("c", "3");
    await microtasks();

    expect(fake.saved).toHaveLength(1);
  });

  test("works in memory and warns once when the host has no storage dir", async () => {
    const fake = installFakePlatform({persistent: false});
    const warn = spyOn(console, "warn").mockImplementation(() => {});
    try {
      const storage = createLocalStorage();
      storage.setItem("a", "1");
      storage.setItem("b", "2");
      await microtasks();

      expect(storage.getItem("a")).toBe("1");
      expect(fake.saved).toEqual([]);
      expect(warn.mock.calls).toEqual([["localStorage is not persisted: the host set no storage_dir"]]);
    } finally {
      warn.mockRestore();
    }
  });
});

describe("installStorage", () => {
  afterEach(() => {
    uninstallFakePlatform();
  });

  test("installs separate localStorage and sessionStorage stores and the Storage class", () => {
    installFakePlatform();
    const scope: Record<string, unknown> = {};

    installStorage(scope);

    expect(scope.localStorage).toBeInstanceOf(CrStorage);
    expect(scope.sessionStorage).toBeInstanceOf(CrStorage);
    expect(scope.localStorage).not.toBe(scope.sessionStorage);
    expect(scope.Storage).toBe(CrStorage);
  });

  test("keeps existing stores", () => {
    const existing = {};
    const scope: Record<string, unknown> = {localStorage: existing, sessionStorage: existing};

    installStorage(scope);

    expect(scope.localStorage).toBe(existing);
    expect(scope.sessionStorage).toBe(existing);
  });
});
