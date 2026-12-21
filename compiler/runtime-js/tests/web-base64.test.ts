import {describe, expect, test} from "bun:test";

import {crAtob, crBtoa, installBase64} from "../src/globals/base64.js";
import {CrDOMException} from "../src/globals/dom-exception.js";
import {thrown} from "./support/thrown.js";

const EVERY_BYTE = Array.from({length: 256}, (_, code) => String.fromCharCode(code)).join("");

const BTOA_INPUTS = ["", "f", "fo", "foo", "foob", "fooba", "foobar", "\u0000ÿ\u0080", "hello world!", EVERY_BYTE, EVERY_BYTE.repeat(50)];

const ATOB_INPUTS = [
  "",
  "Zg==",
  "Zm8=",
  "Zm9v",
  "Zg",
  "Zm8",
  "Zm9vYmFy",
  " Zm9v YmFy ",
  "Zm9v\nYmFy\t\r\f",
  "Zg=",
  "Z===",
  "Zg===",
  "Z",
  "ZZZZZ",
  "Zm9v=",
  "=Zm9v",
  "Zm=9v",
  "ab-c",
  "ab_c",
  "Zm9v!",
  "AA==AA==",
  "////",
  "++++",
  "YQ",
  "YR==",
  "abéc",
  " Zm9v",
];

function outcome(decode: () => string): string {
  try {
    return `ok:${decode()}`;
  } catch (error) {
    return `throws:${error instanceof Error ? error.name : String(error)}`;
  }
}

function expectInvalidCharacterError(run: () => unknown): void {
  const error = thrown(run);
  expect(error).toBeInstanceOf(CrDOMException);
  expect(error.name).toBe("InvalidCharacterError");
  expect((error as CrDOMException).code).toBe(5);
}

describe("crBtoa", () => {
  test.each(BTOA_INPUTS.map((input): [string, string] => [JSON.stringify(input.slice(0, 20)), input]))("encodes %s like native btoa", (_, input) => {
    expect(crBtoa(input)).toBe(btoa(input));
  });

  test.each([
    [123, "123"],
    [null, "null"],
    [undefined, "undefined"],
  ])("converts %p like String()", (input, text) => {
    expect(crBtoa(input)).toBe(btoa(text));
  });

  test.each(["€", "日本", "aĀ", "😀"])("rejects %p with an InvalidCharacterError", (input) => {
    expectInvalidCharacterError(() => crBtoa(input));
  });

  test("requires an argument", () => {
    expect(() => (crBtoa as () => string)()).toThrow(TypeError);
  });
});

describe("crAtob", () => {
  test.each(ATOB_INPUTS.map((input): [string] => [input]))("decodes or rejects %p like native atob", (input) => {
    expect(outcome(() => crAtob(input))).toBe(outcome(() => atob(input)));
  });

  test("round trips every byte value", () => {
    expect(crAtob(crBtoa(EVERY_BYTE))).toBe(EVERY_BYTE);
  });

  test("round trips a long input", () => {
    const long = EVERY_BYTE.repeat(100);
    expect(crAtob(crBtoa(long))).toBe(long);
  });

  test("rejects invalid input with an InvalidCharacterError", () => {
    expectInvalidCharacterError(() => crAtob("a"));
  });

  test("decodes null like the string null", () => {
    expect(crAtob(null)).toBe(atob("null"));
  });

  test("requires an argument", () => {
    expect(() => (crAtob as () => string)()).toThrow(TypeError);
  });
});

describe("installBase64", () => {
  test("fills missing globals", () => {
    const globals: Record<string, unknown> = {};
    installBase64(globals);
    expect(globals.atob).toBe(crAtob);
    expect(globals.btoa).toBe(crBtoa);
  });

  test("keeps existing globals", () => {
    const globals: Record<string, unknown> = {atob, btoa};
    installBase64(globals);
    expect(globals.atob).toBe(atob);
    expect(globals.btoa).toBe(btoa);
  });
});
