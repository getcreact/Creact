import {describe, expect, test} from "bun:test";

import {extract, styleOf} from "./support/extract";

describe("effect resets", () => {
  test("none resets box-shadow, transform and filter", () => {
    expect(styleOf(".x:hover{box-shadow:none;transform:none;filter:none}", "x:hover")).toEqual({
      boxShadow: "none",
      transform: "none",
      filter: "none",
    });
  });

  test("none resets text-shadow", () => {
    expect(styleOf(".x{text-shadow:none}")).toEqual({textShadow: "none"});
  });
});

describe("background shorthand", () => {
  test("a color sets the background color", () => {
    expect(styleOf(".x{background:red}")).toEqual({backgroundColor: "#ff0000"});
  });

  test("a gradient sets the background image", () => {
    expect(styleOf(".x{background:linear-gradient(to right, red, blue)}")).toEqual({
      backgroundImage: "linear-gradient(to right, #ff0000, #0000ff)",
    });
  });

  test("a gradient with a color sets both the background image and color", () => {
    expect(styleOf(".x{background:linear-gradient(red, blue) green}")).toEqual({
      backgroundImage: "linear-gradient(to bottom, #ff0000, #0000ff)",
      backgroundColor: "#008000",
    });
  });

  test("an image url is dropped with a warning", () => {
    const result = extract(".x{background:url(a.png)}");

    expect(result.styles.x).toEqual({});
    expect(result.warnings).toEqual(["[creact] test.css:1:4  .x { background:url(a.png) }  dropped: background: url() images are not supported [gradient]"]);
  });
});

describe("inset, gap and aspect-ratio values emit instead of dropping", () => {
  test("inset with a percentage-and-length calc keeps both parts per side", () => {
    expect(styleOf(".x{inset:calc(10px + 5%)}")).toEqual({
      top: "calc(5% + 10px)",
      right: "calc(5% + 10px)",
      bottom: "calc(5% + 10px)",
      left: "calc(5% + 10px)",
    });
  });

  test("inset with a resolvable calc sets every side", () => {
    expect(styleOf(".x{inset:calc(10px + 1rem)}")).toEqual({top: 26, right: 26, bottom: 26, left: 26});
  });

  test("gap: normal is zero", () => {
    expect(styleOf(".x{gap:normal}")).toEqual({gap: 0});
  });

  test("gap with a percentage-and-length calc keeps both parts", () => {
    expect(styleOf(".x{gap:calc(10px + 5%)}")).toEqual({gap: "calc(5% + 10px)"});
  });

  test("padding with a percentage-and-length calc keeps both parts", () => {
    expect(styleOf(".x{padding:calc(10px + 5%) 0}")).toEqual({paddingY: "calc(5% + 10px)", paddingX: 0});
  });

  test("aspect-ratio: auto is emitted", () => {
    expect(styleOf(".x{aspect-ratio:auto}")).toEqual({aspectRatio: "auto"});
  });

  test("aspect-ratio: auto with a ratio emits the ratio", () => {
    expect(styleOf(".x{aspect-ratio:auto 16/9}")).toEqual({aspectRatio: 1.7777778});
  });
});
