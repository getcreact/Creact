import {describe, expect, test} from "bun:test";

import {CrTextEncoder} from "../src/globals/encoding/text-codecs.js";
import {CrEventTarget} from "../src/globals/event-target.js";
import {CrHeaders} from "../src/globals/fetch/headers.js";
import {CrRequest} from "../src/globals/fetch/request.js";
import {CrFormData} from "../src/globals/form-data.js";
import {CrURL} from "../src/globals/url.js";
import {CrURLSearchParams} from "../src/globals/url/search-params.js";
import {clone, cloneFailure} from "./support/structured-clone-calls.js";

class AppUrl extends CrURL {}

const weakTypes = globalThis as unknown as {
  WeakRef: new (target: object) => object;
  FinalizationRegistry: new (cleanup: () => void) => object;
};

const UNCLONEABLE: [string, () => unknown][] = [
  ["a symbol", () => Symbol("x")],
  ["a function", () => () => 1],
  ["a method on an object", () => ({f() {}})],
  ["a symbol in an array", () => [1, Symbol.iterator]],
  ["a Symbol wrapper", () => Object(Symbol("s"))],
  ["a WeakMap", () => new WeakMap()],
  ["a WeakSet", () => new WeakSet()],
  ["a WeakRef", () => new weakTypes.WeakRef({})],
  ["a FinalizationRegistry", () => new weakTypes.FinalizationRegistry(() => {})],
  ["a Promise", () => Promise.resolve(1)],
  ["a nested Promise", () => ({p: new Promise(() => {})})],
  ["an EventTarget", () => new CrEventTarget()],
  ["a URL", () => new CrURL("https://a.test/")],
  ["a URL subclass", () => new AppUrl("https://a.test/")],
  ["URLSearchParams", () => new CrURLSearchParams("a=1")],
  ["Headers", () => new CrHeaders({a: "1"})],
  ["a Request", () => new CrRequest("https://a.test/")],
  ["FormData", () => new CrFormData()],
  ["a nested TextEncoder", () => ({nested: new CrTextEncoder()})],
];

describe("crStructuredClone rejects", () => {
  test.each(UNCLONEABLE)("%s with a DataCloneError DOMException", (_, make) => {
    expect(cloneFailure(make())).toBe("DataCloneError:dom");
  });
});

describe("crStructuredClone transfer lists", () => {
  test.each([
    ["a plain object", () => [{}]],
    ["the same buffer twice", () => Array(2).fill(new ArrayBuffer(4))],
    ["a typed array", () => [new Uint8Array(2)]],
  ] as [string, () => unknown[]][])("rejects %s with a DataCloneError", (_, transfer) => {
    expect(cloneFailure(1, {transfer: transfer()})).toBe("DataCloneError:dom");
  });

  test("rejects cloning a buffer that a transfer detached", () => {
    const detached = new ArrayBuffer(2);
    clone(1, {transfer: [detached]});
    expect(cloneFailure(detached)).toBe("DataCloneError:dom");
  });

  test("leaves the transfer buffers intact when the clone fails", () => {
    const buffer = new ArrayBuffer(4);
    expect(cloneFailure({buffer, f: () => 1}, {transfer: [buffer]})).toBe("DataCloneError:dom");
    expect(buffer.byteLength).toBe(4);
  });
});
