import {describe, expect, test} from "bun:test";

import {CrDOMException, installDOMException} from "../src/globals/dom-exception.js";

const LEGACY_CODES: [string, number][] = [
  ["IndexSizeError", 1],
  ["HierarchyRequestError", 3],
  ["InvalidCharacterError", 5],
  ["NotFoundError", 8],
  ["NotSupportedError", 9],
  ["InvalidStateError", 11],
  ["SyntaxError", 12],
  ["InvalidAccessError", 15],
  ["SecurityError", 18],
  ["NetworkError", 19],
  ["AbortError", 20],
  ["QuotaExceededError", 22],
  ["TimeoutError", 23],
  ["DataCloneError", 25],
  ["EncodingError", 0],
  ["NotAllowedError", 0],
  ["Whatever", 0],
];

const CONSTANTS: [string, number][] = [
  ["INDEX_SIZE_ERR", 1],
  ["SYNTAX_ERR", 12],
  ["VALIDATION_ERR", 16],
  ["NETWORK_ERR", 19],
  ["ABORT_ERR", 20],
  ["QUOTA_EXCEEDED_ERR", 22],
  ["TIMEOUT_ERR", 23],
  ["DATA_CLONE_ERR", 25],
];

describe("CrDOMException", () => {
  test("defaults to an empty message, the name Error and code 0", () => {
    const exception = new CrDOMException();
    expect([exception.message, exception.name, exception.code]).toEqual(["", "Error", 0]);
  });

  test.each(LEGACY_CODES)("%s has the legacy code %p like native", (name, code) => {
    const exception = new CrDOMException("m", name);
    expect([exception.name, exception.code]).toEqual([name, code]);
    expect(exception.code).toBe(new DOMException("m", name).code);
  });

  test("the options form sets name, code and cause", () => {
    const cause = new Error("root");
    const exception = new CrDOMException("msg", {name: "TimeoutError", cause}) as CrDOMException & {cause: unknown};
    expect([exception.name, exception.code, exception.cause]).toEqual(["TimeoutError", 23, cause]);
  });

  test("is an Error with a stack", () => {
    const exception = new CrDOMException("went wrong", "AbortError");
    expect(exception).toBeInstanceOf(Error);
    expect(typeof exception.stack).toBe("string");
  });

  test("stringifies as name and message", () => {
    expect(String(new CrDOMException("went wrong", "AbortError"))).toBe("AbortError: went wrong");
  });

  test("reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrDOMException())).toBe("[object DOMException]");
  });

  test("has no enumerable own properties", () => {
    expect(Object.keys(new CrDOMException("m", "AbortError"))).toEqual([]);
  });
});

describe("CrDOMException constants", () => {
  test.each(CONSTANTS)("%s is %p like native", (key, value) => {
    expect(Reflect.get(CrDOMException, key)).toBe(value);
    expect(Reflect.get(DOMException, key)).toBe(value);
  });

  test("instances see the constants too", () => {
    expect(Reflect.get(new CrDOMException(), "NOT_FOUND_ERR")).toBe(8);
  });
});

describe("installDOMException", () => {
  test("fills a missing global", () => {
    const globals: Record<string, unknown> = {};
    installDOMException(globals);
    expect(globals.DOMException).toBe(CrDOMException);
  });

  test("keeps an existing global", () => {
    const existing = function Existing() {};
    const globals: Record<string, unknown> = {DOMException: existing};
    installDOMException(globals);
    expect(globals.DOMException).toBe(existing);
  });
});
