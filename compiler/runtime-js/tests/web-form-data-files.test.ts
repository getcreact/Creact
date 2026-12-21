import {describe, expect, test} from "bun:test";

import {blobBytes, CrBlob} from "../src/globals/blob.js";
import {CrFile} from "../src/globals/blob/file.js";
import {CrFormData} from "../src/globals/form-data.js";

function storedValue(append: (data: CrFormData) => void): CrFile {
  const data = new CrFormData();
  append(data);
  const value = data.get("f");
  if (!(value instanceof CrFile)) throw new Error("expected a stored File");

  return value;
}

describe("CrFormData file values", () => {
  test("a Blob becomes a File named blob with the blob's type", () => {
    const file = storedValue((data) => data.append("f", new CrBlob(["hi"], {type: "text/plain"})));
    expect([file.name, file.type]).toEqual(["blob", "text/plain"]);
  });

  test("a Blob with a filename becomes a File with that name", () => {
    expect(storedValue((data) => data.append("f", new CrBlob(["hi"]), "a.txt")).name).toBe("a.txt");
  });

  test("a File without a filename is stored as it is", () => {
    const file = new CrFile(["abc"], "old.txt");
    expect(storedValue((data) => data.append("f", file))).toBe(file);
  });

  test("set stores a File without a filename as it is", () => {
    const file = new CrFile(["abc"], "old.txt");
    expect(storedValue((data) => data.set("f", file))).toBe(file);
  });

  test("a File with a filename is copied under the new name with its bytes, type and lastModified", () => {
    const file = new CrFile(["abc"], "old.txt", {type: "text/plain", lastModified: 77});
    const stored = storedValue((data) => data.append("f", file, "new.txt"));
    expect(stored).not.toBe(file);
    expect([stored.name, stored.type, stored.lastModified]).toEqual(["new.txt", "text/plain", 77]);
    expect(blobBytes(stored)).toBe(blobBytes(file));
  });

  test("a filename with a string value throws a TypeError", () => {
    expect(() => new CrFormData().append("a", "x", "f.txt")).toThrow(TypeError);
  });
});
