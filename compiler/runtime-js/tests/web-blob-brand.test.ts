import {describe, expect, test} from "bun:test";

import {blobBytes, blobFromBytes, CrBlob, isBlob} from "../src/globals/blob.js";
import {CrFile, isFile} from "../src/globals/blob/file.js";

function getterOf(prototype: object, key: string): (this: unknown) => unknown {
  const getter = Object.getOwnPropertyDescriptor(prototype, key)?.get;
  if (getter === undefined) throw new Error(`expected a getter for ${key}`);

  return getter;
}

const blob = new CrBlob(["x"]);
const file = new CrFile(["x"], "x.txt");
const fileLookAlike = Object.create(CrFile.prototype) as object;

describe("isBlob", () => {
  test.each([
    ["a blob", blob],
    ["a file", file],
  ])("accepts %s", (_, value) => {
    expect(isBlob(value)).toBe(true);
  });

  test.each([
    ["a look-alike", fileLookAlike],
    ["a blob-shaped object", {size: 1, type: ""}],
    ["a string", "blob"],
    ["a number", 1],
    ["null", null],
    ["undefined", undefined],
  ] as [string, unknown][])("rejects %s", (_, value) => {
    expect(isBlob(value)).toBe(false);
  });
});

describe("isFile", () => {
  test("accepts a file", () => {
    expect(isFile(file)).toBe(true);
  });

  test.each([
    ["a blob", blob],
    ["a look-alike", fileLookAlike],
    ["a file-shaped object", {name: "x"}],
    ["a string", "file"],
    ["null", null],
    ["undefined", undefined],
  ] as [string, unknown][])("rejects %s", (_, value) => {
    expect(isFile(value)).toBe(false);
  });
});

describe("blobBytes and blobFromBytes", () => {
  test("blobBytes gives the bytes synchronously", () => {
    expect(Array.from(blobBytes(new CrBlob(["hi"])))).toEqual([0x68, 0x69]);
  });

  test("blobBytes rejects a non-blob", () => {
    expect(() => blobBytes({} as never)).toThrow(TypeError);
  });

  test("blobFromBytes wraps the bytes without copying", () => {
    const bytes = new Uint8Array([1, 2, 3]);
    expect(blobBytes(blobFromBytes(bytes, "x"))).toBe(bytes);
  });

  test("blobFromBytes makes a blob with a lower-cased type", () => {
    const wrapped = blobFromBytes(new Uint8Array(0), "Application/Octet-Stream");
    expect(isBlob(wrapped)).toBe(true);
    expect(wrapped.type).toBe("application/octet-stream");
  });
});

describe("wrong receivers", () => {
  test.each(["size", "type"])("the Blob %s getter throws Illegal invocation", (key) => {
    expect(() => getterOf(CrBlob.prototype, key).call({})).toThrow("Illegal invocation: not a Blob");
  });

  test.each(["name", "lastModified"])("the File %s getter throws Illegal invocation on a blob", (key) => {
    expect(() => getterOf(CrFile.prototype, key).call(new CrBlob())).toThrow("Illegal invocation: not a File");
  });

  test("slice throws a TypeError", () => {
    expect(() => CrBlob.prototype.slice.call({} as CrBlob)).toThrow(TypeError);
  });

  test.each(["text", "arrayBuffer", "bytes"] as const)("%s returns a rejected promise instead of throwing", async (reader) => {
    const reading: unknown = Reflect.apply(CrBlob.prototype[reader], {}, []);
    expect(reading).toBeInstanceOf(Promise);
    await expect(reading).rejects.toThrow("Illegal invocation: not a Blob");
  });
});
