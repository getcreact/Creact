import {describe, expect, test} from "bun:test";

import {inspect} from "../src/globals/console/inspect.js";
import type {CrInspectOptions} from "../src/globals/console/types.js";

class Foo {
  x = 1;
}
class Bar extends Foo {}

type InspectCase = [name: string, value: () => unknown, expected: string, options?: CrInspectOptions];

const functionCases: InspectCase[] = [
  ["named function", () => function named() {}, "[Function: named]"],
  ["anonymous function", () => (() => () => {})(), "[Function (anonymous)]"],
  ["async function", () => async function af() {}, "[AsyncFunction: af]"],
  ["generator function", () => function* gf() {}, "[GeneratorFunction: gf]"],
  ["async generator function", () => async function* ag() {}, "[AsyncGeneratorFunction: ag]"],
  ["class", () => Foo, "[class Foo]"],
  ["class extends", () => Bar, "[class Bar extends Foo]"],
  ["anonymous class", () => (() => class {})(), "[class (anonymous)]"],
  ["function with props", () => Object.assign(function f() {}, {a: 1}), "[Function: f] { a: 1 }"],
];

const instanceCases: InspectCase[] = [
  ["class instance", () => new Foo(), "Foo { x: 1 }"],
  ["empty class instance", () => new (class Empty {})(), "Empty {}"],
  ["subclass instance", () => new Bar(), "Bar { x: 1 }"],
  ["null prototype", () => Object.assign(Object.create(null), {a: 1}), "[Object: null prototype] { a: 1 }"],
  ["empty null prototype", () => Object.create(null), "[Object: null prototype] {}"],
  [
    "getters are not invoked",
    () => ({
      get a(): number {
        throw new Error("invoked");
      },
      set b(_v: unknown) {},
      get c(): number {
        return 1;
      },
      set c(_v: unknown) {},
    }),
    "{ a: [Getter], b: [Setter], c: [Getter/Setter] }",
  ],
  [
    "toStringTag getter",
    () =>
      new (class T {
        get [Symbol.toStringTag](): string {
          return "Tagged";
        }
      })(),
    "T [Tagged] {}",
  ],
  ["inherited toStringTag", () => Object.create({[Symbol.toStringTag]: "Proto"}, {z: {value: 1, enumerable: true}}), "Object [Proto] { z: 1 }"],
  ["symbol key (deviation)", () => ({[Symbol("k")]: 1}), "{ [Symbol(k)]: 1 }"],
  ["own toStringTag (deviation)", () => ({[Symbol.toStringTag]: "X", a: 1}), "{ a: 1, [Symbol(Symbol.toStringTag)]: 'X' }"],
];

const customCases: InspectCase[] = [
  [
    "custom inspect string",
    () => ({
      [Symbol.for("nodejs.util.inspect.custom")](depth: number): string {
        return `CUSTOM ${depth}`;
      },
    }),
    "CUSTOM 2",
  ],
  [
    "custom inspect returning an object",
    () => ({
      inner: {
        [Symbol.for("nodejs.util.inspect.custom")](): unknown {
          return {replaced: true};
        },
      },
    }),
    "{ inner: { replaced: true } }",
  ],
];

function inspectsAs(...[, value, expected, options]: InspectCase): void {
  expect(inspect(value(), options)).toBe(expected);
}

describe("inspect functions", () => {
  test.each(functionCases)("%s", inspectsAs);
});

describe("inspect instances", () => {
  test.each(instanceCases)("%s", inspectsAs);
});

describe("inspect custom inspect", () => {
  test.each(customCases)("%s", inspectsAs);
});

describe("inspect custom inspect hooks", () => {
  test("receive depth, options and inspect", () => {
    let seen: unknown[] = [];
    const value = {
      [Symbol.for("nodejs.util.inspect.custom")](...args: unknown[]): string {
        seen = args;

        return "ok";
      },
    };

    expect(inspect({value})).toBe("{ value: ok }");
    expect(seen[0]).toBe(1);
    expect(seen[1]).toMatchObject({breakLength: 80});
    expect(seen[2]).toBe(inspect);
  });

  test("multi-line output is indented", () => {
    const value = {[Symbol.for("nodejs.util.inspect.custom")]: () => "a\nb"};

    expect(inspect({value})).toBe("{\n  value: a\n  b\n}");
  });
});
