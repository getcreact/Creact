import {describe, expect, test} from "bun:test";
import {formatGrid, percentChange} from "../bench/format.js";

describe("bench formatting", () => {
  test("percent change of a growth carries a plus", () => {
    expect(percentChange(10, 12)).toBe("+20.0%");
  });

  test("percent change of a drop carries a minus", () => {
    expect(percentChange(10, 7.5)).toBe("-25.0%");
  });

  test("percent change of an equal value is zero", () => {
    expect(percentChange(10, 10)).toBe("0.0%");
  });

  test("percent change from zero to zero is zero", () => {
    expect(percentChange(0, 0)).toBe("0%");
  });

  test("percent change from zero to a value is a dash", () => {
    expect(percentChange(0, 1)).toBe("-");
  });

  test("percent change without a base is a dash", () => {
    expect(percentChange(null, 1)).toBe("-");
  });

  test("grid pads every column but the last", () => {
    expect(
      formatGrid([
        ["a", "bb", "c"],
        ["long", "x", "y"],
      ]),
    ).toBe("a     bb  c\nlong  x   y\n");
  });
});
