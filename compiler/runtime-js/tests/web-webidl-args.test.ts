import {describe, expect, test} from "bun:test";

import {constructing, executing, HTTP_TOKEN, requireArgs, toUSVString} from "../src/globals/webidl/args.js";
import {thrown} from "./support/thrown.js";

describe("error text", () => {
  test("executing uses the browser wording", () => {
    expect(executing("append", "FormData")).toBe("Failed to execute 'append' on 'FormData'");
  });

  test("constructing uses the browser wording", () => {
    expect(constructing("Blob")).toBe("Failed to construct 'Blob'");
  });
});

describe("requireArgs", () => {
  test.each([
    [1, undefined],
    [3, 2],
  ] as [number, number | undefined][])("passes with %p arguments when %p are required", (present, required) => {
    expect(() => requireArgs("X", present, required)).not.toThrow();
  });

  test("throws a singular TypeError when one argument is missing", () => {
    const error = thrown(() => requireArgs("X", 0));
    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toBe("X: 1 argument required, but only 0 present.");
  });

  test("throws a plural TypeError when more arguments are required", () => {
    const error = thrown(() => requireArgs("X", 1, 2));
    expect(error).toBeInstanceOf(TypeError);
    expect(error.message).toBe("X: 2 arguments required, but only 1 present.");
  });
});

describe("toUSVString", () => {
  test.each([
    ["a\ud800b", "a\ufffdb"],
    ["a\udc00b", "a\ufffdb"],
    ["\udc00\ud800", "\ufffd\ufffd"],
    ["\ud800", "\ufffd"],
  ])("replaces the lone surrogates in %p", (input, output) => {
    expect(toUSVString(input)).toBe(output);
  });

  test.each(["x😀y", "plain"])("keeps %p unchanged", (input) => {
    expect(toUSVString(input)).toBe(input);
  });

  test.each([
    [12, "12"],
    [null, "null"],
    [undefined, "undefined"],
  ])("stringifies %p", (input, output) => {
    expect(toUSVString(input)).toBe(output);
  });
});

describe("HTTP_TOKEN", () => {
  test.each(["Content-Type", "x!#$%&'*+-.^_`|~9"])("accepts %p", (token) => {
    expect(HTTP_TOKEN.test(token)).toBe(true);
  });

  test.each(["", "a b", "a:b", "é"])("rejects %p", (token) => {
    expect(HTTP_TOKEN.test(token)).toBe(false);
  });
});
