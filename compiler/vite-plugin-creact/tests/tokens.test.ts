import {describe, expect, test} from "bun:test";

import {stringifyToken} from "../src/values/tokens";

describe("percentage tokens", () => {
  test.each([0.4, 0.4000000059604645])("a bare percentage node of %p prints as 40%", (fraction) => {
    expect(stringifyToken({type: "percentage", value: fraction})).toBe("40%");
  });

  test.each([0.4, 0.4000000059604645])("a token-wrapped percentage node of %p prints as 40%", (fraction) => {
    expect(stringifyToken({type: "token", value: {type: "percentage", value: fraction}})).toBe("40%");
  });
});
