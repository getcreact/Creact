import {describe, expect, test} from "bun:test";

import {roundFloat} from "../src/values/number-format";

describe("roundFloat", () => {
  test("a double that is not a float32 rounds to the shortest float32 text", () => {
    expect(roundFloat(4 / 3)).toBe(1.3333334);
  });

  test.each([4 / 3, 96 / 2.54, 0.1, 1e-7, 123456.789])("rounding %p twice gives the same number", (value) => {
    expect(roundFloat(roundFloat(value))).toBe(roundFloat(value));
  });
});
