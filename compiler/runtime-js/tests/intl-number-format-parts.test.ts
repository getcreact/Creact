import {describe, expect, test} from "bun:test";

import {CrNumberFormat} from "../src/globals/intl/number/number-format.js";

const NBSP = String.fromCharCode(0xa0);

describe("CrNumberFormat.formatToParts", () => {
  test("en-US currency splits sign, symbol, groups and fraction", () => {
    expect(new CrNumberFormat("en-US", {style: "currency", currency: "USD"}).formatToParts(-1234.5)).toEqual([
      {type: "minusSign", value: "-"},
      {type: "currency", value: "$"},
      {type: "integer", value: "1"},
      {type: "group", value: ","},
      {type: "integer", value: "234"},
      {type: "decimal", value: "."},
      {type: "fraction", value: "50"},
    ]);
  });

  test("nl-NL currency puts the symbol and a no-break space before the sign", () => {
    expect(new CrNumberFormat("nl-NL", {style: "currency", currency: "EUR"}).formatToParts(-1234.5)).toEqual([
      {type: "currency", value: "€"},
      {type: "literal", value: NBSP},
      {type: "minusSign", value: "-"},
      {type: "integer", value: "1"},
      {type: "group", value: "."},
      {type: "integer", value: "234"},
      {type: "decimal", value: ","},
      {type: "fraction", value: "50"},
    ]);
  });

  test("scientific notation has exponent parts", () => {
    expect(new CrNumberFormat("en-US", {notation: "scientific"}).formatToParts(-0.00012)).toEqual([
      {type: "minusSign", value: "-"},
      {type: "integer", value: "1"},
      {type: "decimal", value: "."},
      {type: "fraction", value: "2"},
      {type: "exponentSeparator", value: "E"},
      {type: "exponentMinusSign", value: "-"},
      {type: "exponentInteger", value: "4"},
    ]);
  });

  test("long compact notation has a compact part", () => {
    expect(new CrNumberFormat("en-US", {notation: "compact", compactDisplay: "long"}).formatToParts(2500000)).toEqual([
      {type: "integer", value: "2"},
      {type: "decimal", value: "."},
      {type: "fraction", value: "5"},
      {type: "literal", value: " "},
      {type: "compact", value: "million"},
    ]);
  });

  test("a long compound unit is one unit part", () => {
    const kilometersPerHour = new CrNumberFormat("de-DE", {style: "unit", unit: "kilometer-per-hour", unitDisplay: "long"});

    expect(kilometersPerHour.formatToParts(50)).toEqual([
      {type: "integer", value: "50"},
      {type: "literal", value: " "},
      {type: "unit", value: "Kilometer pro Stunde"},
    ]);
  });

  test("NaN is a single nan part", () => {
    expect(new CrNumberFormat("en-US").formatToParts(Number.NaN)).toEqual([{type: "nan", value: "NaN"}]);
  });
});
