import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";

const MEDIA = "(min-width: 600px)";

function mediaEntryAfterTopStyle(rule: string): unknown {
  return extract(`.a { border-top-style: dashed; } @media ${MEDIA} { .a { ${rule} } }`).mq[MEDIA]?.a;
}

describe("cascade: shorthands and longhands", () => {
  test("a shorthand after a longhand clears the longhand", () => {
    const {styles} = extract(`.a { padding-left: 5px; padding: 10px; }`);
    expect(styles.a).toEqual({paddingX: 10, paddingY: 10});
  });

  test("a shorthand in a later rule clears the earlier longhand", () => {
    const {styles} = extract(`.a { margin-top: 5px; } .a { margin: 10px 20px; }`);
    expect(styles.a).toEqual({marginX: 20, marginY: 10});
  });

  test("a longhand after a shorthand overrides one side", () => {
    const {styles} = extract(`.a { padding: 10px; } .a { padding-left: 5px; }`);
    expect(styles.a).toEqual({paddingX: 10, paddingY: 10, paddingLeft: 5});
  });

  test("a shorthand inside @media clears the longhands it overrides", () => {
    const {styles, mq} = extract(`.a { padding-left: 5px; } @media (min-width: 600px) { .a { padding: 10px; } }`);
    expect(styles.a).toEqual({paddingLeft: 5, _rank: 1});
    expect(mq["(min-width: 600px)"]?.a).toEqual({
      paddingX: 10,
      paddingY: 10,
      paddingLeft: null,
      _rank: 2,
    });
  });

  test("border clears an earlier side style", () => {
    const {styles} = extract(`.a { border-top-style: dashed; border: 1px solid red; }`);
    expect(styles.a).toEqual({borderStyle: "solid", borderWidth: 1, borderColor: "#ff0000"});
  });

  test("border-style clears an earlier side style", () => {
    const {styles} = extract(`.a { border-left-style: dashed; border-style: dotted; }`);
    expect(styles.a).toEqual({borderStyle: "dotted"});
  });

  test("border inside @media resets the side style it overrides", () => {
    expect(mediaEntryAfterTopStyle("border: 1px solid red")).toEqual({
      borderTopStyle: null,
      borderStyle: "solid",
      borderWidth: 1,
      borderColor: "#ff0000",
      _rank: 2,
    });
  });

  test("border-style inside @media resets the side style it overrides", () => {
    expect(mediaEntryAfterTopStyle("border-style: dotted")).toEqual({
      borderTopStyle: null,
      borderStyle: "dotted",
      _rank: 2,
    });
  });

  test("a side shorthand replaces that side's style", () => {
    const {styles} = extract(`.a { border-top-style: dashed; border-top: 2px solid red; }`);
    expect(styles.a).toEqual({
      borderTopStyle: "solid",
      borderTopWidth: 2,
      borderTopColor: "#ff0000",
    });
  });

  test("outline replaces the earlier outline longhands", () => {
    const {styles} = extract(`.a { outline-style: dashed; outline-width: 3px; outline: 2px solid blue; }`);
    expect(styles.a).toEqual({outlineStyle: "solid", outlineWidth: 2, outlineColor: "#0000ff"});
  });

  test("text-decoration resets an earlier style and thickness", () => {
    const {styles} = extract(`.a { text-decoration-style: wavy; text-decoration-thickness: 2px; text-decoration: none; }`);
    expect(styles.a).toEqual({
      textDecorationLine: "none",
      textDecorationColor: "currentColor",
      textDecorationStyle: "solid",
      textDecorationThickness: "auto",
    });
  });

  test("overscroll-behavior replaces an earlier axis value", () => {
    const {styles} = extract(`.a { overscroll-behavior-x: none; overscroll-behavior: contain; }`);
    expect(styles.a).toEqual({overscrollBehaviorX: "contain", overscrollBehaviorY: "contain"});
  });

  test.each([
    ["line-clamp: 3; -webkit-line-clamp: 2", 2],
    ["-webkit-line-clamp: 2; line-clamp: 3", 3],
  ])("line-clamp and -webkit-line-clamp share one key, the later wins in %s", (declarations, lineClamp) => {
    expect(extract(`.a { ${declarations}; }`).styles.a).toEqual({lineClamp});
  });
});

describe("cascade: border styles", () => {
  test("border-style after border: none keeps the declared width to show", () => {
    const {styles} = extract(`.x { border: none; } .x { border-style: solid; }`);
    expect(styles.x).toEqual({borderStyle: "solid", borderWidth: 3, borderColor: "currentColor"});
  });

  test("a uniform border-style clears earlier per-side styles", () => {
    const {styles} = extract(`.x { border-style: solid dashed; } .x { border-style: dotted; }`);
    expect(styles.x).toEqual({borderStyle: "dotted"});
  });

  test("per-side border-style clears an earlier uniform style", () => {
    const {styles} = extract(`.x { border-style: dotted; } .x { border-style: solid dashed; }`);
    expect(styles.x).toEqual({
      borderTopStyle: "solid",
      borderRightStyle: "dashed",
      borderBottomStyle: "solid",
      borderLeftStyle: "dashed",
    });
  });

  test("a side shorthand keeps the border shorthand's style next to its own", () => {
    const {styles} = extract(`.x { border: 1px solid red; } .x { border-top: 2px dashed blue; }`);
    expect(styles.x).toEqual({
      borderStyle: "solid",
      borderWidth: 1,
      borderColor: "#ff0000",
      borderTopStyle: "dashed",
      borderTopWidth: 2,
      borderTopColor: "#0000ff",
    });
  });
});
