import {describe, expect, test} from "bun:test";

import {CrFormData, isFormData} from "../src/globals/form-data.js";

type FormDataMethod = "append" | "set" | "delete" | "get" | "getAll" | "has" | "forEach" | "entries" | "keys" | "values";

function callUnchecked(receiver: unknown, method: FormDataMethod, ...args: unknown[]): unknown {
  const implementation: unknown = Reflect.get(CrFormData.prototype, method);
  if (typeof implementation !== "function") throw new Error(`FormData has no ${method}`);

  return Reflect.apply(implementation, receiver, args);
}

const WRONG_RECEIVER_CALLS: [FormDataMethod, unknown[]][] = [
  ["append", ["a", "b"]],
  ["set", ["a", "b"]],
  ["delete", ["a"]],
  ["get", ["a"]],
  ["getAll", ["a"]],
  ["has", ["a"]],
  ["forEach", [() => {}]],
  ["entries", []],
  ["keys", []],
  ["values", []],
];

describe("CrFormData argument checks", () => {
  test.each(["append", "set"] as FormDataMethod[])("%s with one argument throws the browser message", (method) => {
    expect(() => callUnchecked(new CrFormData(), method, "a")).toThrow(new TypeError(`Failed to execute '${method}' on 'FormData': 2 arguments required, but only 1 present.`));
  });

  test.each(["get", "getAll", "has", "delete"] as FormDataMethod[])("%s without arguments throws the browser message", (method) => {
    expect(() => callUnchecked(new CrFormData(), method)).toThrow(new TypeError(`Failed to execute '${method}' on 'FormData': 1 argument required, but only 0 present.`));
  });

  test("forEach needs a function", () => {
    expect(() => callUnchecked(new CrFormData(), "forEach", 1)).toThrow(TypeError);
  });

  test.each(WRONG_RECEIVER_CALLS)("%s on a wrong receiver throws Illegal invocation", (method, args) => {
    expect(() => callUnchecked({}, method, ...args)).toThrow("Illegal invocation: not a FormData");
  });
});

describe("isFormData", () => {
  test("accepts a real instance", () => {
    expect(isFormData(new CrFormData())).toBe(true);
  });

  test.each([
    ["a look-alike", Object.create(CrFormData.prototype) as object],
    ["an object with append", {append() {}}],
    ["a string", "x"],
    ["null", null],
    ["undefined", undefined],
  ] as [string, unknown][])("rejects %s", (_, candidate) => {
    expect(isFormData(candidate)).toBe(false);
  });
});
