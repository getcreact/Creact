import {describe, expect, test} from "bun:test";

import {extract, styleOf} from "./support/extract";

describe("border shorthands", () => {
  test("border sets width, style and color", () => {
    expect(styleOf(".x{border:1px solid red}")).toEqual({borderWidth: 1, borderStyle: "solid", borderColor: "#ff0000"});
  });

  test("border-top sets that side", () => {
    expect(styleOf(".x{border-top:2px dashed blue}")).toEqual({borderTopStyle: "dashed", borderTopWidth: 2, borderTopColor: "#0000ff"});
  });

  test("border: none keeps the initial width for the runtime to zero", () => {
    expect(styleOf(".x{border:none}")).toEqual({borderStyle: "none", borderWidth: 3, borderColor: "currentColor"});
  });

  test("a hidden side keeps its declared width", () => {
    expect(styleOf(".x{border-left:2px hidden red}")).toEqual({borderLeftStyle: "hidden", borderLeftWidth: 2, borderLeftColor: "#ff0000"});
  });
});

describe("border-style", () => {
  test("equal sides set the single style", () => {
    expect(styleOf(".x{border-style:dotted dotted}")).toEqual({borderStyle: "dotted"});
  });

  test("differing sides set every side without warnings", () => {
    const result = extract(".x{border-style:solid dashed}");

    expect(result.styles.x).toEqual({
      borderTopStyle: "solid",
      borderRightStyle: "dashed",
      borderBottomStyle: "solid",
      borderLeftStyle: "dashed",
    });
    expect(result.warnings).toEqual([]);
  });

  test("four values map clockwise from the top", () => {
    expect(styleOf(".x{border-style:solid dashed dotted double}")).toEqual({
      borderTopStyle: "solid",
      borderRightStyle: "dashed",
      borderBottomStyle: "dotted",
      borderLeftStyle: "double",
    });
  });
});

describe("border-width", () => {
  test("a width keyword becomes its px value", () => {
    expect(styleOf(".x{border-width:thin}")).toEqual({borderWidth: 1});
  });

  test("differing sides set every side", () => {
    expect(styleOf(".x{border-width:1px 2px}")).toEqual({
      borderTopWidth: 1,
      borderRightWidth: 2,
      borderBottomWidth: 1,
      borderLeftWidth: 2,
    });
  });
});
