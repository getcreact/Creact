import {describe, expect, test} from "bun:test";

import {extract, styleOf} from "./support/extract";

function onlyWarning(css: string): string | undefined {
  const result = extract(css);
  expect(result.styles.x).toEqual({});
  expect(result.warnings).toHaveLength(1);

  return result.warnings[0];
}

describe("clamp(), min() and max()", () => {
  test("clamp() picks the clamped value", () => {
    expect(styleOf(".x{width:clamp(10px,40px,20px)}")).toEqual({width: 20});
    expect(styleOf(".x{width:clamp(1rem,10px,40px)}")).toEqual({width: 16});
  });

  test("clamp() with viewport units stays live for the runtime", () => {
    expect(styleOf(".x{width:clamp(10px,5vw,40px)}")).toEqual({width: "clamp(10px, 5vw, 40px)"});
    expect(styleOf(".x{height:clamp(100px,5dvh,400px)}")).toEqual({height: "clamp(100px, 5vh, 400px)"});
  });

  test("min() and max() over one unit compare their arguments", () => {
    expect(styleOf(".x{width:min(10px,2rem)}")).toEqual({width: 10});
    expect(styleOf(".x{width:max(10px,2rem)}")).toEqual({width: 32});
  });

  test("min() and max() over viewport units stay live", () => {
    expect(styleOf(".x{width:min(10px,5vw)}")).toEqual({width: "min(10px, 5vw)"});
    expect(styleOf(".x{width:max(10px,5vw)}")).toEqual({width: "max(10px, 5vw)"});
    expect(styleOf(".x{max-width:min(90vw, 600px)}")).toEqual({maxWidth: "min(90vw, 600px)"});
  });

  test.each([
    ["width:min(100%, 600px)", {width: "min(100%, 600px)"}],
    ["width:max(50%, 10px)", {width: "max(50%, 10px)"}],
    ["width:clamp(40px, 100%, 64px)", {width: "clamp(40px, 100%, 64px)"}],
    ["width:min(calc(50% + 1px), 20px)", {width: "min(calc(50% + 1px), 20px)"}],
    ["padding-top:calc(10px + min(5%, 2vw))", {paddingTop: "calc(10px + min(5%, 2vw))"}],
  ])("%s mixing a percentage and a length resolves at layout time", (declaration, expected) => {
    expect(styleOf(`.x{${declaration}}`)).toEqual(expected);
  });
});

describe("calc()", () => {
  test("sums lengths of different units", () => {
    expect(styleOf(".x{width:calc(10px + 1rem)}")).toEqual({width: 26});
  });

  test("keeps the viewport terms of a layout length live", () => {
    expect(styleOf(".x{height:calc(100svh - 64px)}")).toEqual({height: "calc(100vh - 64px)"});
    expect(styleOf(".x{width:calc(50% + 2vw - 1rem)}")).toEqual({width: "calc(50% + 2vw - 16px)"});
    expect(styleOf(".x{margin-left:calc(1vmin + 1vmax)}")).toEqual({marginLeft: "calc(1vmin + 1vmax)"});
  });

  test("mixing a percentage and a length keeps both parts for layout", () => {
    expect(styleOf(".x{width:calc(10px + 5%)}")).toEqual({width: "calc(5% + 10px)"});
    expect(styleOf(".x{height:calc(100% - 1rem)}")).toEqual({height: "calc(100% - 16px)"});
    expect(styleOf(".x{max-width:calc(50% + 2 * 4px)}")).toEqual({maxWidth: "calc(50% + 8px)"});
    expect(styleOf(".x{min-height:calc((100% - 20px) / 2)}")).toEqual({minHeight: "calc(50% - 10px)"});
  });

  test("mixing a percentage and a length reaches every layout length", () => {
    expect(styleOf(".x{padding-left:calc(5% + 1px);margin-top:calc(5% + 2px);top:calc(50% - 3px);flex-basis:calc(25% + 4px)}")).toEqual({
      paddingLeft: "calc(5% + 1px)",
      marginTop: "calc(5% + 2px)",
      top: "calc(50% - 3px)",
      flexBasis: "calc(25% + 4px)",
    });
  });

  test("mixing a percentage and a length reaches the flex shorthand basis", () => {
    expect(styleOf(".x{flex:1 1 calc(50% - 8px)}").flexBasis).toBe("calc(50% - 8px)");
  });

  test("parts that cancel collapse to a single unit", () => {
    expect(styleOf(".x{width:calc(50% + 10px - 10px)}")).toEqual({width: "50%"});
    expect(styleOf(".x{width:calc(10px + 5% - 5%)}")).toEqual({width: 10});
  });
});

describe("a mix of percentage and length where only one unit fits", () => {
  test("min() is dropped with the min/max/clamp reason", () => {
    expect(onlyWarning(".x{border-top-left-radius:min(10px, 5%)}")).toContain(
      "dropped: borderTopLeftRadius: min()/max()/clamp() mixing percent and px values fits only layout lengths [unsupported-value]",
    );
  });

  test("calc() is dropped with the calc reason", () => {
    expect(onlyWarning(".x{border-top-left-radius:calc(10px + 5%)}")).toContain(
      "dropped: borderTopLeftRadius: calc() mixing percent and px values fits only layout lengths [unsupported-value]",
    );
  });

  test.each(["min(100%, 20px)", "clamp(40px, 100%, 64px)"])("font-size: %s is dropped with the min/max/clamp reason", (value) => {
    expect(onlyWarning(`.x{font-size:${value}}`)).toContain("dropped: fontSize: min()/max()/clamp() mixing percent and px values fits only layout lengths");
  });
});

describe("number precision", () => {
  test("single-precision noise is rounded away", () => {
    expect(styleOf(".x{opacity:0.3;line-height:1.3}")).toEqual({opacity: 0.3, lineHeight: 1.3});
    expect(styleOf(".x{width:30%}")).toEqual({width: "30%"});
    expect(styleOf(":root{--z:0.3}.x{opacity:var(--z)}")).toEqual({opacity: 0.3});
  });
});
