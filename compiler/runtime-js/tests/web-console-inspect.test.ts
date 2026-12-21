import {describe, expect, test} from "bun:test";

import {inspect} from "../src/globals/console/inspect.js";
import type {CrInspectOptions} from "../src/globals/console/types.js";

class Foo {
  x = 1;
}

type InspectCase = [name: string, value: () => unknown, expected: string, options?: CrInspectOptions];

const primitiveCases: InspectCase[] = [
  ["string", () => "hello", "'hello'"],
  ["single quote picks double quotes", () => "it's", '"it\'s"'],
  ["both quotes pick backticks", () => `it's "x"`, '`it\'s "x"`'],
  ["all quotes escape single", () => 'it\'s "x" `y`', "'it\\'s \"x\" `y`'"],
  ["control characters", () => `a\nb\t\x01\x7f${String.fromCharCode(92)}`, "'a\\nb\\t\\x01\\x7F\\\\'"],
  ["number", () => 42, "42"],
  ["negative zero", () => -0, "-0"],
  ["NaN", () => Number.NaN, "NaN"],
  ["bigint", () => 10n, "10n"],
  ["symbol", () => Symbol("x"), "Symbol(x)"],
  ["empty symbol", () => Symbol(), "Symbol()"],
  ["undefined", () => undefined, "undefined"],
  ["null", () => null, "null"],
  ["boolean", () => true, "true"],
  ["long string splits at newlines", () => `${"a".repeat(30)}\n${"b".repeat(60)}`, "'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\\n' +\n  'bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb'"],
];

const containerCases: InspectCase[] = [
  ["array", () => [1, 2, 3], "[ 1, 2, 3 ]"],
  ["empty array", () => [], "[]"],
  ["empty object", () => ({}), "{}"],
  ["strings in arrays", () => ["a", "b'c"], "[ 'a', \"b'c\" ]"],
  // biome-ignore lint/suspicious/noSparseArray: holes are the point
  ["sparse array", () => [1, , , 4], "[ 1, <2 empty items>, 4 ]"],
  // biome-ignore lint/suspicious/noSparseArray: holes are the point
  ["trailing holes", () => [1, , ,], "[ 1, <2 empty items> ]"],
  ["only holes", () => new Array(5), "[ <5 empty items> ]"],
  ["array extra props", () => Object.assign([1, 2], {foo: "bar"}), "[ 1, 2, foo: 'bar' ]"],
  ["object", () => ({a: 1, b: "x"}), "{ a: 1, b: 'x' }"],
  ["quoted keys", () => ({"a-b": 1, $c: 2, _d: 3, "1": 4, "it's": 5}), "{ '1': 4, 'a-b': 1, '$c': 2, _d: 3, \"it's\": 5 }"],
  ["nested past depth", () => ({a: {b: {c: {d: 1}}}}), "{ a: { b: { c: [Object] } } }"],
  ["nested arrays past depth", () => ({a: [[[[1]]]]}), "{ a: [ [ [Array] ] ] }"],
  ["nested class past depth", () => ({a: {b: {c: new Foo()}}}), "{ a: { b: { c: [Foo] } } }"],
  ["depth 0", () => ({a: {b: 1}}), "{ a: [Object] }", {depth: 0}],
  ["depth Infinity", () => ({a: {b: {c: {d: {e: 1}}}}}), "{\n  a: {\n    b: { c: { d: { e: 1 } } }\n  }\n}", {depth: Infinity}],
  ["depth null", () => ({a: {b: {c: {d: 1}}}}), "{\n  a: { b: { c: { d: 1 } } }\n}", {depth: null}],
  ["empty object at depth", () => ({a: {b: {c: {}}}}), "{ a: { b: { c: {} } } }"],
  ["nested arrays", () => [[1, [2, [3]]]], "[ [ 1, [ 2, [Array] ] ] ]"],
  ["compact nesting", () => ({a: [1, 2], b: {c: {d: 1}}}), "{ a: [ 1, 2 ], b: { c: { d: 1 } } }"],
  ["objects in array", () => [{a: 1, b: 2}, {c: 3}], "[ { a: 1, b: 2 }, { c: 3 } ]"],
  ["array subclass", () => new (class MyArr extends Array {})(3).fill(0), "MyArr(3) [ 0, 0, 0 ]"],
];

const cycleCases: InspectCase[] = [
  [
    "self reference",
    () => {
      const o: Record<string, unknown> = {a: 1};
      o.self = o;

      return o;
    },
    "<ref *1> { a: 1, self: [Circular *1] }",
  ],
  [
    "reference through array",
    () => {
      const o: {list: unknown[]} = {list: []};
      o.list.push(o, {back: o});

      return o;
    },
    "<ref *1> { list: [ [Circular *1], { back: [Circular *1] } ] }",
  ],
];

const collectionCases: InspectCase[] = [
  [
    "Map",
    () =>
      new Map([
        ["a", 1],
        ["b", 2],
      ]),
    "Map(2) { 'a' => 1, 'b' => 2 }",
  ],
  ["empty Map", () => new Map(), "Map(0) {}"],
  ["Set", () => new Set([1]), "Set(1) { 1 }"],
  ["Set of objects", () => new Set<unknown>([{a: 1}, [2]]), "Set(2) { { a: 1 }, [ 2 ] }"],
  ["empty Set", () => new Set(), "Set(0) {}"],
  ["nested Map", () => new Map([[{k: 1}, new Set([1, 2])]]), "Map(1) { { k: 1 } => Set(2) { 1, 2 } }"],
  ["WeakMap", () => new WeakMap(), "WeakMap { <items unknown> }"],
  ["WeakSet", () => new WeakSet(), "WeakSet { <items unknown> }"],
  ["Uint8Array", () => new Uint8Array([1, 2, 3]), "Uint8Array(3) [ 1, 2, 3 ]"],
  ["empty Uint8Array", () => new Uint8Array(0), "Uint8Array(0) []"],
  ["Float64Array", () => new Float64Array([1.5, -0]), "Float64Array(2) [ 1.5, -0 ]"],
  ["BigInt64Array", () => new BigInt64Array([1n]), "BigInt64Array(1) [ 1n ]"],
  ["ArrayBuffer", () => new Uint8Array([1, 2]).buffer, "ArrayBuffer { [Uint8Contents]: <01 02>, byteLength: 2 }"],
  ["DataView", () => new DataView(new ArrayBuffer(2)), "DataView {\n  byteLength: 2,\n  byteOffset: 0,\n  buffer: ArrayBuffer { [Uint8Contents]: <00 00>, byteLength: 2 }\n}"],
];

const builtinCases: InspectCase[] = [
  ["Date", () => new Date(0), "1970-01-01T00:00:00.000Z"],
  ["invalid Date", () => new Date(Number.NaN), "Invalid Date"],
  ["RegExp", () => /a\/b/gi, "/a\\/b/gi"],
  ["boxed Number", () => Object(3), "[Number: 3]"],
  ["boxed String", () => Object("x"), "[String: 'x']"],
  ["boxed Boolean", () => Object(false), "[Boolean: false]"],
  ["boxed BigInt", () => Object(1n), "[BigInt: 1n]"],
  ["boxed Symbol", () => Object(Symbol("s")), "[Symbol: Symbol(s)]"],
  ["generator object", () => (function* () {})(), "Object [Generator] {}"],
  ["Promise (deviation)", () => Promise.resolve(1), "Promise {}"],
];

function inspectsAs(...[, value, expected, options]: InspectCase): void {
  expect(inspect(value(), options)).toBe(expected);
}

describe("inspect primitives", () => {
  test.each(primitiveCases)("%s", inspectsAs);
});

describe("inspect containers", () => {
  test.each(containerCases)("%s", inspectsAs);
});

describe("inspect cycles", () => {
  test.each(cycleCases)("%s", inspectsAs);
});

describe("inspect collections", () => {
  test.each(collectionCases)("%s", inspectsAs);
});

describe("inspect builtins", () => {
  test.each(builtinCases)("%s", inspectsAs);
});
