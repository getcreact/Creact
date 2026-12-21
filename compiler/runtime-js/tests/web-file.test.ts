import {describe, expect, test} from "bun:test";

import {blobBytes, CrBlob} from "../src/globals/blob.js";
import {CrFile, fileFromBytes} from "../src/globals/blob/file.js";

describe("CrFile", () => {
  test("keeps its name, type and content", async () => {
    const file = new CrFile(["data"], "notes.txt", {type: "text/plain"});
    expect([file.name, file.type, file.size, file.webkitRelativePath]).toEqual(["notes.txt", "text/plain", 4, ""]);
    expect(await file.text()).toBe("data");
  });

  test("stamps lastModified with the current time", () => {
    const before = Date.now();
    const file = new CrFile([], "f");
    expect(file.lastModified).toBeGreaterThanOrEqual(before);
    expect(file.lastModified).toBeLessThanOrEqual(Date.now());
  });

  test("truncates a given lastModified", () => {
    expect(new CrFile([], "f", {lastModified: 42.9}).lastModified).toBe(42);
  });

  test("stringifies the name", () => {
    expect(new CrFile([], 123 as unknown as string).name).toBe("123");
  });

  test("replaces lone surrogates in the name with U+FFFD", () => {
    expect(new CrFile([], "a\ud800b").name).toBe("a\ufffdb");
  });

  test("needs two arguments", () => {
    expect(() => new (CrFile as unknown as new (parts: unknown) => CrFile)([])).toThrow(TypeError);
  });

  test("reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrFile([], "f"))).toBe("[object File]");
  });

  test("slicing gives a plain blob", () => {
    const slice = new CrFile(["abc"], "a").slice(1);
    expect(slice).toBeInstanceOf(CrBlob);
    expect(slice).not.toBeInstanceOf(CrFile);
    expect(slice.size).toBe(2);
  });
});

describe("fileFromBytes", () => {
  const bytes = new Uint8Array([1, 2, 3]);
  const file = fileFromBytes(bytes, "a.bin", "Application/X-Thing", 1234);

  test("makes a CrFile with the name, lower-cased type and lastModified", () => {
    expect(file).toBeInstanceOf(CrFile);
    expect([file.name, file.type, file.lastModified]).toEqual(["a.bin", "application/x-thing", 1234]);
  });

  test("wraps the bytes without copying", () => {
    expect(blobBytes(file)).toBe(bytes);
  });
});
