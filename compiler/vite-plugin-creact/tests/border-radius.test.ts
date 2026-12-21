import {describe, expect, test} from "bun:test";

import {styleOf} from "./support/extract";

describe("border-radius", () => {
  test("equal corners collapse to a single borderRadius", () => {
    expect(styleOf(".x{border-radius:8px}")).toEqual({borderRadius: 8});
  });

  test("differing corners emit one key per corner", () => {
    expect(styleOf(".x{border-radius:24px 4px 24px 4px}")).toEqual({
      borderTopLeftRadius: 24,
      borderTopRightRadius: 4,
      borderBottomRightRadius: 24,
      borderBottomLeftRadius: 4,
    });
  });

  test("two values expand in the CSS corner order", () => {
    expect(styleOf(".x{border-radius:10px 20px}")).toEqual({
      borderTopLeftRadius: 10,
      borderTopRightRadius: 20,
      borderBottomRightRadius: 10,
      borderBottomLeftRadius: 20,
    });
  });
});

describe("border-radius percentages", () => {
  test("a percentage corner longhand is kept", () => {
    expect(styleOf(".x{border-top-left-radius:50%}")).toEqual({borderTopLeftRadius: "50%"});
  });

  test("a uniform percentage is emitted per corner", () => {
    expect(styleOf(".x{border-radius:50%}")).toEqual({
      borderTopLeftRadius: "50%",
      borderTopRightRadius: "50%",
      borderBottomRightRadius: "50%",
      borderBottomLeftRadius: "50%",
    });
  });

  test("mixed percentage and length corners keep every corner", () => {
    expect(styleOf(".x{border-radius:50% 10px}")).toEqual({
      borderTopLeftRadius: "50%",
      borderTopRightRadius: 10,
      borderBottomRightRadius: "50%",
      borderBottomLeftRadius: 10,
    });
  });
});
