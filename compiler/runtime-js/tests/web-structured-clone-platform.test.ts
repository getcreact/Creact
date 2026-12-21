import {describe, expect, test} from "bun:test";

import {blobBytes, CrBlob} from "../src/globals/blob.js";
import {CrFile} from "../src/globals/blob/file.js";
import {CrDOMException} from "../src/globals/dom-exception.js";
import {clone} from "./support/structured-clone-calls.js";

describe("crStructuredClone errors", () => {
  const cause = new RangeError("inner");
  const original = new TypeError("outer", {cause}) as TypeError & {extra?: number};
  original.extra = 1;
  const copy = clone(original) as TypeError & {extra?: number};

  test("an error is copied with its type and message", () => {
    expect(copy).not.toBe(original);
    expect(copy).toBeInstanceOf(TypeError);
    expect(copy.message).toBe("outer");
  });

  test("an error keeps its stack", () => {
    expect(copy.stack).toBe(original.stack);
  });

  test("an error keeps a copy of its cause", () => {
    expect(copy.cause).toBeInstanceOf(RangeError);
    expect((copy.cause as Error).message).toBe("inner");
  });

  test("an error drops other properties", () => {
    expect(copy.extra).toBeUndefined();
    expect(Object.keys(copy)).toEqual([]);
  });

  test("an error with an unknown name becomes an Error", () => {
    class MyError extends Error {
      name = "MyError";
    }
    const unknown = clone(new MyError("m"));
    expect(unknown.constructor).toBe(Error);
    expect([unknown.name, unknown.message]).toEqual(["Error", "m"]);
  });

  test.each([EvalError, RangeError, ReferenceError, SyntaxError, URIError])("a %p keeps its type", (ErrorType) => {
    expect(clone(new ErrorType("x"))).toBeInstanceOf(ErrorType);
  });

  test("an error without a message keeps an empty message", () => {
    expect(clone(new Error()).message).toBe("");
  });

  test("a DOMException keeps its name and code", () => {
    const exception = clone(new CrDOMException("m", "AbortError"));
    expect(exception).toBeInstanceOf(CrDOMException);
    expect([exception.name, exception.message, exception.code]).toEqual(["AbortError", "m", 20]);
  });
});

describe("crStructuredClone blobs", () => {
  test("a Blob is copied with its type and bytes", async () => {
    const blob = new CrBlob(["abc"], {type: "text/plain"});
    const copy = clone(blob);
    expect(copy).not.toBe(blob);
    expect(copy).toBeInstanceOf(CrBlob);
    expect(copy.type).toBe("text/plain");
    expect(await copy.text()).toBe("abc");
  });

  test("a File is copied with its name, lastModified, type and bytes", () => {
    const file = clone({file: new CrFile(["x"], "a.txt", {type: "text/plain", lastModified: 5})}).file;
    expect(file).toBeInstanceOf(CrFile);
    expect([file.name, file.lastModified, file.type]).toEqual(["a.txt", 5, "text/plain"]);
    expect(Array.from(blobBytes(file))).toEqual([0x78]);
  });
});

describe("structuredClone of tagged objects", () => {
  test("a plain object tagged as Promise clones as a plain object", () => {
    const tagged = {[Symbol.toStringTag]: "Promise", value: 1};

    expect(clone(tagged) as unknown).toEqual({value: 1});
  });
});
