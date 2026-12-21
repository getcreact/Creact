import {describe, expect, test} from "bun:test";

import type {CrDecimal} from "../src/globals/intl/number/types.js";
import {decimalFromString, toDecimal} from "../src/globals/intl/number/decimal.js";

const FORTY_DIGITS = "1234567890123456789012345678901234567891";

function wholeDecimal(digits: string): CrDecimal {
  return {negative: false, digits, exponent: 0};
}

describe("toDecimal", () => {
  const CASES: [unknown, CrDecimal][] = [
    [42, {negative: false, digits: "42", exponent: 0}],
    [1200, {negative: false, digits: "12", exponent: 2}],
    [-3.25, {negative: true, digits: "325", exponent: -2}],
    [1e21, {negative: false, digits: "1", exponent: 21}],
    [1.5e-7, {negative: false, digits: "15", exponent: -8}],
    [0, {negative: false, digits: "", exponent: 0}],
    [-0, {negative: true, digits: "", exponent: 0}],
    [123456789012345678901234567890n, {negative: false, digits: "12345678901234567890123456789", exponent: 1}],
    [-45n, {negative: true, digits: "45", exponent: 0}],
    [0n, {negative: false, digits: "", exponent: 0}],
    [true, {negative: false, digits: "1", exponent: 0}],
    [false, {negative: false, digits: "", exponent: 0}],
    [null, {negative: false, digits: "", exponent: 0}],
    ["1.10", {negative: false, digits: "11", exponent: -1}],
  ];

  test.each(CASES)("%p", (value, expected) => {
    expect(toDecimal(value)).toEqual(expected);
  });

  test.each([Number.NaN, undefined])("%p stays NaN", (value) => {
    expect(toDecimal(value)).toBeNaN();
  });

  test.each([Infinity, -Infinity])("%p stays an infinity", (value) => {
    expect(toDecimal(value)).toBe(value);
  });

  test("a symbol throws", () => {
    expect(() => toDecimal(Symbol("x"))).toThrow(TypeError);
  });

  test.each([
    ["an object", {valueOf: () => "2.50"}, {negative: false, digits: "25", exponent: -1}],
    ["a Date", new Date(1500), {negative: false, digits: "15", exponent: 2}],
    ["a BigInt object", Object(7n), wholeDecimal("7")],
  ])("%s converts through valueOf", (_kind, value, expected) => {
    expect(toDecimal(value)).toEqual(expected);
  });

  test("an object whose valueOf returns an object falls back to toString", () => {
    expect(toDecimal({valueOf: () => ({}), toString: () => "12"})).toEqual(wholeDecimal("12"));
  });

  test("a plain object converts through its toString to NaN", () => {
    expect(toDecimal({})).toBeNaN();
  });

  test("an array converts through its joined toString", () => {
    expect(toDecimal([8])).toEqual(wholeDecimal("8"));
  });

  test.each([
    ["a null-prototype object", Object.create(null)],
    ["an object whose valueOf and toString return objects", {valueOf: () => ({}), toString: () => ({})}],
  ])("%s throws", (_kind, value) => {
    expect(() => toDecimal(value)).toThrow(TypeError);
  });

  test("Symbol.toPrimitive wins over valueOf and gets the number hint", () => {
    const hints: string[] = [];
    const value = {
      [Symbol.toPrimitive]: (hint: string) => {
        hints.push(hint);

        return "1.10";
      },
      valueOf: () => 5,
    };

    expect(toDecimal(value)).toEqual({negative: false, digits: "11", exponent: -1});
    expect(hints).toEqual(["number"]);
  });

  test.each([
    ["returns an object", {[Symbol.toPrimitive]: () => ({})}],
    ["is no function", {[Symbol.toPrimitive]: 1}],
  ])("a Symbol.toPrimitive that %s throws", (_kind, value) => {
    expect(() => toDecimal(value)).toThrow(TypeError);
  });

  test("a null Symbol.toPrimitive is ignored", () => {
    expect(toDecimal({[Symbol.toPrimitive]: null, valueOf: () => 3})).toEqual(wholeDecimal("3"));
  });

  test("a function converts like any object", () => {
    expect(toDecimal(Object.assign(() => 0, {valueOf: () => 9}))).toEqual(wholeDecimal("9"));
  });
});

describe("decimalFromString", () => {
  const CASES: [string, CrDecimal][] = [
    ["", {negative: false, digits: "", exponent: 0}],
    ["   ", {negative: false, digits: "", exponent: 0}],
    [" \t12\n", {negative: false, digits: "12", exponent: 0}],
    ["+1.50", {negative: false, digits: "15", exponent: -1}],
    [".5", {negative: false, digits: "5", exponent: -1}],
    ["5.", {negative: false, digits: "5", exponent: 0}],
    ["1e3", {negative: false, digits: "1", exponent: 3}],
    ["1E-3", {negative: false, digits: "1", exponent: -3}],
    ["-12.5e+2", {negative: true, digits: "125", exponent: 1}],
    ["007", {negative: false, digits: "7", exponent: 0}],
    [FORTY_DIGITS, {negative: false, digits: FORTY_DIGITS, exponent: 0}],
    [`0.${FORTY_DIGITS}`, {negative: false, digits: FORTY_DIGITS, exponent: -40}],
    ["0x1F", {negative: false, digits: "31", exponent: 0}],
    ["0o17", {negative: false, digits: "15", exponent: 0}],
    ["0b101", {negative: false, digits: "5", exponent: 0}],
    ["0X10", {negative: false, digits: "16", exponent: 0}],
    ["-0", {negative: true, digits: "", exponent: 0}],
    ["-0.00", {negative: true, digits: "", exponent: 0}],
  ];

  test.each(CASES)("%p", (text, expected) => {
    expect(decimalFromString(text)).toEqual(expected);
  });

  test.each([
    ["Infinity", Infinity],
    ["+Infinity", Infinity],
    [" -Infinity ", -Infinity],
  ])("%p parses to %p", (text, expected) => {
    expect(decimalFromString(text)).toBe(expected);
  });

  test.each(["infinity", "-0x1", "+0b1", "0x", "1_000", "1e", ".", "+", "abc", "1 2", "1.2.3", "12px", "1n"])("%p is NaN", (text) => {
    expect(decimalFromString(text)).toBeNaN();
  });
});
