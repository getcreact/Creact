import {describe, expect, test} from "bun:test";

import type {CrUnitConverter} from "../src/types";
import {calcFailure, colorFailure, degText, effectColorToHex, lengthPercentText, percentageOf, pxText, serializeAll, serialized, unsupported} from "../src/values/serialized";

const converter: CrUnitConverter = {
  rootFontSizePx: 16,
  emFontSizePx: 16,
  viewportWidth: 1280,
  viewportHeight: 720,
};

function dimension(value: number, unit: string): unknown {
  return {type: "dimension", value: {unit, value}};
}

function percentage(fraction: number): unknown {
  return {type: "percentage", value: fraction};
}

const calc = {type: "calc", value: {type: "sum", value: []}};
const red = {type: "rgb", r: 255, g: 0, b: 0, alpha: 1};
const currentColor = {type: "currentcolor"};

describe("serializeAll", () => {
  test("joins the item texts with the separator", () => {
    const result = serializeAll(["a", "b", "c"], ", ", (item) => serialized(String(item)));

    expect(result).toEqual({ok: true, text: "a, b, c"});
  });

  test("an empty list gives an empty text", () => {
    expect(serializeAll([], ", ", () => unsupported("never"))).toEqual({ok: true, text: ""});
  });

  test("returns the first failure and skips the items after it", () => {
    const seen: unknown[] = [];
    const result = serializeAll(["a", "b", "c"], " ", (item) => {
      seen.push(item);

      return item === "b" ? unsupported("b is bad") : serialized(String(item));
    });

    expect(result).toEqual({ok: false, reason: "b is bad"});
    expect(seen).toEqual(["a", "b"]);
  });
});

describe("pxText", () => {
  test("a px dimension keeps its value", () => {
    expect(pxText(dimension(12, "px"), converter)).toBe("12px");
  });

  test("rounds to three decimals", () => {
    expect(pxText(dimension(1.23456, "px"), converter)).toBe("1.235px");
  });

  test("a non-length node or null gives null", () => {
    expect(pxText({type: "keyword"}, converter)).toBeNull();
    expect(pxText(null, converter)).toBeNull();
  });
});

describe("degText", () => {
  test("a deg angle keeps its value", () => {
    expect(degText({type: "deg", value: 45})).toBe("45deg");
  });

  test("turn and rad convert to deg rounded to three decimals", () => {
    expect(degText({type: "turn", value: 0.25})).toBe("90deg");
    expect(degText({type: "rad", value: 1})).toBe("57.296deg");
  });

  test("a non-angle node or null gives null", () => {
    expect(degText({type: "keyword", value: 1})).toBeNull();
    expect(degText(null)).toBeNull();
  });
});

describe("percentageOf", () => {
  test("a percentage node gives its fraction", () => {
    expect(percentageOf(percentage(0.3))).toBe(0.3);
  });

  test("anything else gives null", () => {
    expect(percentageOf(dimension(30, "px"))).toBeNull();
    expect(percentageOf({type: "percentage", value: "30"})).toBeNull();
    expect(percentageOf(0.3)).toBeNull();
  });
});

describe("lengthPercentText", () => {
  test("a px dimension keeps its value", () => {
    expect(lengthPercentText(dimension(10, "px"), converter)).toBe("10px");
  });

  test("a rem dimension goes through the converter", () => {
    expect(lengthPercentText(dimension(1.5, "rem"), {...converter, rootFontSizePx: 20})).toBe("30px");
  });

  test("a percentage prints as a rounded percent", () => {
    expect(lengthPercentText(percentage(0.3), converter)).toBe("30%");
    expect(lengthPercentText(percentage(1 - 0.7), converter)).toBe("30%");
  });

  test("calc and null give null", () => {
    expect(lengthPercentText(calc, converter)).toBeNull();
    expect(lengthPercentText(null, converter)).toBeNull();
  });
});

describe("effectColorToHex", () => {
  test("a colour becomes hex", () => {
    expect(effectColorToHex(red)).toBe("#ff0000");
  });

  test("currentColor gives null", () => {
    expect(effectColorToHex(currentColor)).toBeNull();
  });
});

describe("failure reasons", () => {
  test("calcFailure names calc only for a calc node", () => {
    expect(calcFailure(calc)).toBe("calc() lengths are not supported");
    expect(calcFailure({type: "keyword"})).toBe("unsupported length");
    expect(calcFailure(null)).toBe("unsupported length");
  });

  test("colorFailure names currentColor only for a currentcolor node", () => {
    expect(colorFailure(currentColor)).toBe("currentColor is not supported");
    expect(colorFailure({type: "lab"})).toBe("unsupported color");
    expect(colorFailure(null)).toBe("unsupported color");
  });
});
