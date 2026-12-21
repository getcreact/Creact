import {describe, expect, test} from "bun:test";

import {CrListFormat} from "../src/globals/intl/list-format.js";

describe("Intl.ListFormat formatToParts", () => {
  test("joins items as elements with literal separators", () => {
    expect(new CrListFormat("en-US").formatToParts(["Motorcycle", "Bus", "Car"])).toEqual([
      {type: "element", value: "Motorcycle"},
      {type: "literal", value: ", "},
      {type: "element", value: "Bus"},
      {type: "literal", value: ", and "},
      {type: "element", value: "Car"},
    ]);
  });

  test("a single item is one element", () => {
    expect(new CrListFormat("en-US").formatToParts(["a"])).toEqual([{type: "element", value: "a"}]);
  });

  test("no items give no parts", () => {
    expect(new CrListFormat("en-US").formatToParts([])).toEqual([]);
  });

  test("empty separators produce no literal", () => {
    expect(new CrListFormat("zh-CN", {type: "unit", style: "narrow"}).formatToParts(["a", "b", "c"])).toEqual([
      {type: "element", value: "a"},
      {type: "element", value: "b"},
      {type: "element", value: "c"},
    ]);
  });

  test("Spanish picks u before an o sound", () => {
    expect(new CrListFormat("es-ES", {type: "disjunction"}).formatToParts(["siete", "ocho"])).toEqual([
      {type: "element", value: "siete"},
      {type: "literal", value: " u "},
      {type: "element", value: "ocho"},
    ]);
  });

  test("Spanish picks y before a diphthong hie", () => {
    expect(new CrListFormat("es-ES").formatToParts(["agua", "hielo"])[1]).toEqual({type: "literal", value: " y "});
  });

  test("four items use the list separator until the last pair", () => {
    const parts = new CrListFormat("nl-NL", {type: "disjunction"}).formatToParts(["a", "b", "c", "d"]);

    expect(parts.map((part) => part.value)).toEqual(["a", ", ", "b", ", ", "c", " of ", "d"]);
  });
});
