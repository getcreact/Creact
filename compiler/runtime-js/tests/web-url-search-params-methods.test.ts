import {describe, expect, test} from "bun:test";

import {CrURLSearchParams} from "../src/globals/url/search-params.js";
import {LONE_HIGH, LONE_LOW, nativeAndCrParams, PILE_OF_POO, type ParamsLike, paramsState} from "./support/search-params-pair.js";

type ParamsCall = ["append" | "set" | "delete", string, ...string[]] | ["sort"];

const SCRIPTS: [string, string, ParamsCall[]][] = [
  [
    "append",
    "a=1",
    [
      ["append", "b", "2"],
      ["append", "a", "3"],
      ["append", "", ""],
    ],
  ],
  ["delete by name", "a=1&b=2&a=3", [["delete", "a"]]],
  ["delete by name and value", "a=1&b=2&a=3&a=1", [["delete", "a", "1"]]],
  ["delete missing", "a=1", [["delete", "z"]]],
  ["set replaces the first and drops the rest", "a=1&b=2&a=3", [["set", "a", "x"]]],
  ["set appends when missing", "a=1", [["set", "b", "2"]]],
  ["sort", "z=1&a=2&m=3&a=1&Z=0&%C3%A9=4&_=5", [["sort"]]],
  [
    "sort by UTF-16 code units",
    "",
    [
      ["append", PILE_OF_POO, "1"],
      ["append", String.fromCharCode(0xfb03), "2"],
      ["append", "a", "3"],
      ["append", PILE_OF_POO, "4"],
    ],
  ],
  ["sort is stable", "b=1&a=1&b=2&a=2&b=3&a=3", [["sort"]]],
  ["lone surrogates in arguments", "", [["append", `x${LONE_HIGH}`, `y${LONE_LOW}`]]],
  ["mixed", "a=1", [["append", "b", "2"], ["set", "a", "3"], ["delete", "b"], ["append", "c", " "], ["sort"]]],
];

const LOOKUPS: [string, string | undefined][] = [
  ["a", undefined],
  ["a", "1"],
  ["a", "2"],
  ["b", undefined],
  ["z", undefined],
  ["", undefined],
];

function applyCall(params: ParamsLike, call: ParamsCall): void {
  if (call[0] === "sort") params.sort();
  else if (call[0] === "append") params.append(call[1], call[2] ?? "");
  else if (call[0] === "set") params.set(call[1], call[2] ?? "");
  else params.delete(call[1], call[2]);
}

function namesSeenWhileEditing(params: ParamsLike): string {
  const seen: string[] = [];

  for (const [name] of params.entries()) {
    seen.push(name);
    if (name === "a") params.delete("b");
    if (name === "d") params.append("e", "5");
  }

  return seen.join("");
}

describe("CrURLSearchParams methods match native", () => {
  test.each(SCRIPTS)("%s", (_, init, calls) => {
    const [native, ours] = nativeAndCrParams(init);

    for (const call of calls) {
      applyCall(native, call);
      applyCall(ours, call);
      expect(paramsState(ours)).toEqual(paramsState(native));
    }
  });

  test.each(LOOKUPS)("get(%p) matches native", (name) => {
    const [native, ours] = nativeAndCrParams("a=1&a=2&b=&=e");
    expect(ours.get(name)).toBe(native.get(name));
  });

  test.each(LOOKUPS)("getAll(%p) matches native", (name) => {
    const [native, ours] = nativeAndCrParams("a=1&a=2&b=&=e");
    expect(ours.getAll(name)).toEqual(native.getAll(name));
  });

  test.each(LOOKUPS)("has(%p, %p) matches native", (name, value) => {
    const [native, ours] = nativeAndCrParams("a=1&a=2&b=&=e");
    expect(ours.has(name, value)).toBe(native.has(name, value));
  });

  test("keys match native", () => {
    const [native, ours] = nativeAndCrParams("a=1&b=2&a=3");
    expect([...ours.keys()]).toEqual([...native.keys()]);
  });

  test("values match native", () => {
    const [native, ours] = nativeAndCrParams("a=1&b=2&a=3");
    expect([...ours.values()]).toEqual([...native.values()]);
  });

  test("iterators see deletes and appends made during iteration like native", () => {
    const [native, ours] = nativeAndCrParams("a=1&b=2&c=3&d=4");
    expect(namesSeenWhileEditing(ours)).toBe(namesSeenWhileEditing(native));
    expect(ours.toString()).toBe(native.toString());
  });
});

describe("CrURLSearchParams iteration", () => {
  test("forEach visits every pair in order", () => {
    const seen: string[] = [];
    new CrURLSearchParams("a=1&b=2").forEach((value, name) => {
      seen.push(`${name}=${value}`);
    });
    expect(seen).toEqual(["a=1", "b=2"]);
  });

  test("forEach passes the params as the third argument", () => {
    const params = new CrURLSearchParams("a=1");
    const owners: unknown[] = [];
    params.forEach((_value, _name, owner) => {
      owners.push(owner);
    });
    expect(owners).toEqual([params]);
  });

  test("forEach calls back with the given thisArg", () => {
    const thisArg = {};
    const receivers: unknown[] = [];
    new CrURLSearchParams("a=1").forEach(function (this: unknown) {
      receivers.push(this);
    }, thisArg);
    expect(receivers[0]).toBe(thisArg);
  });

  test("Symbol.iterator yields the entries", () => {
    expect([...new CrURLSearchParams("a=1")]).toEqual([["a", "1"]]);
  });

  test("iterators are iterable themselves", () => {
    const iterator = new CrURLSearchParams("a=1").keys();
    expect(iterator[Symbol.iterator]()).toBe(iterator);
  });
});

describe("CrURLSearchParams identity", () => {
  test("reports its DOM class name", () => {
    expect(Object.prototype.toString.call(new CrURLSearchParams())).toBe("[object URLSearchParams]");
  });

  test("methods need a real CrURLSearchParams", () => {
    const fake = Object.create(CrURLSearchParams.prototype) as CrURLSearchParams;
    expect(() => fake.append("a", "b")).toThrow(TypeError);
  });
});
