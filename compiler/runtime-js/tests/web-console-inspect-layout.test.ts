import {describe, expect, test} from "bun:test";

import {inspect} from "../src/globals/console/inspect.js";
import type {CrInspectOptions} from "../src/globals/console/types.js";
import {withStack} from "./support/error-stack.js";

class MyError extends Error {}

type InspectCase = [name: string, value: () => unknown, expected: string, options?: CrInspectOptions];

const layoutCases: InspectCase[] = [
  [
    "caps at 100 items",
    () => Array.from({length: 101}, (_, i) => i),
    "[\n   0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11,\n  12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23,\n  24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,\n  36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,\n  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59,\n  60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71,\n  72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83,\n  84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,\n  96, 97, 98, 99,\n  ... 1 more item\n]",
  ],
  [
    "groups numbers",
    () => Array.from({length: 30}, (_, i) => i * 7),
    "[\n    0,   7,  14,  21,  28,  35,  42,  49,\n   56,  63,  70,  77,  84,  91,  98, 105,\n  112, 119, 126, 133, 140, 147, 154, 161,\n  168, 175, 182, 189, 196, 203\n]",
  ],
  ["groups strings", () => Array.from({length: 8}, (_, i) => `s${i}`), "[\n  's0', 's1', 's2',\n  's3', 's4', 's5',\n  's6', 's7'\n]"],
  ["groups objects", () => new Array(7).fill({a: 1}), "[\n  { a: 1 }, { a: 1 },\n  { a: 1 }, { a: 1 },\n  { a: 1 }, { a: 1 },\n  { a: 1 }\n]"],
  ["mixed array pads end", () => [1, "two", 3, "four", 5, "six", 7], "[\n  1, 'two',\n  3, 'four',\n  5, 'six',\n  7\n]"],
  ["seven numbers", () => [1, 2, 3, 4, 5, 6, 7], "[\n  1, 2, 3, 4,\n  5, 6, 7\n]"],
  [
    "breaks past breakLength",
    () => ({
      aaaaaaaaaaaaa: "bbbbbbbbbbbbbbbbbb",
      cccccccccccc: "dddddddddddddddd",
      eeeee: "fffffffff",
    }),
    "{\n  aaaaaaaaaaaaa: 'bbbbbbbbbbbbbbbbbb',\n  cccccccccccc: 'dddddddddddddddd',\n  eeeee: 'fffffffff'\n}",
  ],
  ["just fits", () => ({a: "x".repeat(60)}), "{ a: 'xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx' }"],
  ["just over", () => ({a: "x".repeat(70)}), "{\n  a: 'xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx'\n}"],
  [
    "long string in array",
    () => [`${"a".repeat(30)}\n${"b".repeat(60)}`],
    "[\n  'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\\n' +\n    'bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb'\n]",
  ],
  ["sorted", () => ({b: 1, a: 2, c: 3}), "{ a: 2, b: 1, c: 3 }", {sorted: true}],
  ["sorted nested", () => ({b: 1, a: {d: 1, c: 2}}), "{ a: { c: 2, d: 1 }, b: 1 }", {sorted: true}],
  ["showHidden array", () => [1, 2], "[ 1, 2, [length]: 2 ]", {showHidden: true}],
  ["small breakLength", () => ({a: 1, b: 2, c: 3}), "{\n  a: 1,\n  b: 2,\n  c: 3\n}", {breakLength: 10}],
  ["compact 0", () => ({a: 1}), "{\n  a: 1\n}", {compact: 0}],
];

const errorCases: InspectCase[] = [
  [
    "error with props",
    () => Object.assign(withStack(new Error("boom"), "Error: boom\n    at foo (a.js:1:2)\n    at bar (b.js:3:4)"), {code: "E_X"}),
    "Error: boom\n    at foo (a.js:1:2)\n    at bar (b.js:3:4) {\n  code: 'E_X'\n}",
  ],
  [
    "error cause",
    () => {
      const inner = withStack(new Error("inner"), "Error: inner\n    at x (c.js:1:1)");
      const ErrorWithCause = Error as unknown as new (message: string, options: {cause: unknown}) => Error;

      return withStack(new ErrorWithCause("outer", {cause: inner}), "Error: outer\n    at y (d.js:2:2)");
    },
    "Error: outer\n    at y (d.js:2:2) {\n  [cause]: Error: inner\n      at x (c.js:1:1)\n}",
  ],
  [
    "AggregateError",
    () => {
      const inner = withStack(new Error("a"), "Error: a\n    at q (e.js:1:1)");
      const AggregateErrorCtor = (globalThis as unknown as {AggregateError: new (errors: unknown[], message: string) => Error}).AggregateError;

      return withStack(new AggregateErrorCtor([inner], "many"), "AggregateError: many\n    at r (f.js:1:1)");
    },
    "AggregateError: many\n    at r (f.js:1:1) {\n  [errors]: [\n    Error: a\n        at q (e.js:1:1)\n  ]\n}",
  ],
  ["nested error is indented", () => ({e: withStack(new Error("n"), "Error: n\n    at z (g.js:1:1)")}), "{\n  e: Error: n\n      at z (g.js:1:1)\n}"],
  ["no stack", () => withStack(new Error("boom"), undefined), "[Error: boom]"],
  ["stack without frames", () => withStack(new Error("boom"), "Error: boom"), "[Error: boom]"],
  ["TypeError", () => withStack(new TypeError("t"), "TypeError: t\n    at w (h.js:1:1)"), "TypeError: t\n    at w (h.js:1:1)"],
  ["subclass name", () => withStack(new MyError("m"), "Error: m\n    at v (i.js:1:1)"), "MyError: m\n    at v (i.js:1:1)"],
  ["error in array", () => [withStack(new Error("x"), "Error: x")], "[ [Error: x] ]"],
  ["frames-only stack (QuickJS)", () => withStack(new Error("q"), "    at foo (a.js:1:2)\n    at bar (b.js:3:4)\n"), "Error: q\n    at foo (a.js:1:2)\n    at bar (b.js:3:4)"],
  ["empty stack (QuickJS)", () => withStack(new RangeError("r"), ""), "[RangeError: r]"],
];

function inspectsAs(...[, value, expected, options]: InspectCase): void {
  expect(inspect(value(), options)).toBe(expected);
}

describe("inspect layout", () => {
  test.each(layoutCases)("%s", inspectsAs);
});

describe("inspect errors", () => {
  test.each(errorCases)("%s", inspectsAs);
});
