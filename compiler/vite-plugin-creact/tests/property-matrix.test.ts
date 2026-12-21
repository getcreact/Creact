import {describe, expect, test} from "bun:test";

import EXPECTED from "./fixtures/property-matrix-expected.json";
import {MATRIX_PROPS, MATRIX_VALUES} from "./fixtures/property-matrix-corpus";
import {propertyMatrixDigests} from "./support/property-matrix";

const golden: Readonly<Record<string, string>> = EXPECTED;

describe("property matrix", () => {
  const actual = propertyMatrixDigests();

  test("the golden file lists exactly the matrix properties", () => {
    expect(Object.keys(golden).sort()).toEqual([...MATRIX_PROPS].sort());
  });

  test.each([...MATRIX_PROPS])(`%s is unchanged across all ${MATRIX_VALUES.length} values`, (property) => {
    expect(actual[property]).toBe(golden[property]);
  });
});
