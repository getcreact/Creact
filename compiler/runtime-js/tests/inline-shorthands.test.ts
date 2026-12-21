import {describe, expect, test} from "bun:test";

import {buildPropsForHost} from "../src/reconciler/style/element-style.js";
import {resolveInlineStyleValues} from "../src/reconciler/style/inline-style.js";
import {installStyleGlobalsPerTest} from "./support/style-globals.js";

installStyleGlobalsPerTest({
  vars: {"cr-pad": "4px 8px", "cr-edge": "2px dashed #112233"},
  styles: {
    px: {paddingX: 16},
    side: {borderTopWidth: 5},
  },
});

describe("inline shorthands split into longhands", () => {
  test("border splits into width, style and color", () => {
    expect(resolveInlineStyleValues({border: "1px solid red"})).toEqual({
      borderWidth: 1,
      borderStyle: "solid",
      borderColor: "red",
    });
  });

  test("a side border splits into that side's longhands", () => {
    expect(resolveInlineStyleValues({borderTop: "2px dashed #112233"})).toEqual({
      borderTopWidth: 2,
      borderTopStyle: "dashed",
      borderTopColor: "#112233",
    });
  });

  test("padding follows the one to four value box rule", () => {
    expect(resolveInlineStyleValues({padding: "4px 8px 12px"})).toEqual({
      paddingTop: 4,
      paddingRight: 8,
      paddingBottom: 12,
      paddingLeft: 8,
    });
  });

  test("a single padding value in rem resolves to px on every side", () => {
    expect(resolveInlineStyleValues({padding: "1rem"})).toEqual({
      paddingTop: 16,
      paddingRight: 16,
      paddingBottom: 16,
      paddingLeft: 16,
    });
  });

  test("margin keeps auto sides", () => {
    expect(resolveInlineStyleValues({margin: "0 auto"})).toEqual({
      marginTop: 0,
      marginRight: "auto",
      marginBottom: 0,
      marginLeft: "auto",
    });
  });

  test.each([
    ["1", {flexGrow: 1, flexShrink: 1, flexBasis: "0%"}],
    ["none", {flexGrow: 0, flexShrink: 0, flexBasis: "auto"}],
  ])("the string flex %s splits into grow, shrink and basis", (flex, expected) => {
    expect(resolveInlineStyleValues({flex})).toEqual(expected);
  });

  test("a numeric flex passes through to the host", () => {
    expect(resolveInlineStyleValues({flex: 1})).toEqual({flex: 1});
  });

  test("gap splits into row and column gaps", () => {
    expect(resolveInlineStyleValues({gap: "4px 8px"})).toEqual({rowGap: 4, columnGap: 8});
  });

  test("a padding var() holding several lengths splits after substitution", () => {
    expect(resolveInlineStyleValues({padding: "var(--cr-pad)"})).toEqual({
      paddingTop: 4,
      paddingRight: 8,
      paddingBottom: 4,
      paddingLeft: 8,
    });
  });

  test("a border var() holding width, style and color splits after substitution", () => {
    expect(resolveInlineStyleValues({borderBottom: "var(--cr-edge)"})).toEqual({
      borderBottomWidth: 2,
      borderBottomStyle: "dashed",
      borderBottomColor: "#112233",
    });
  });

  test("a shorthand whose var() is undefined is dropped", () => {
    expect(resolveInlineStyleValues({padding: "var(--cr-missing)"})).toEqual({});
  });

  test("shorthands the host reads natively stay whole", () => {
    expect(resolveInlineStyleValues({overflow: "hidden", background: "none"})).toEqual({
      overflow: "hidden",
      background: "none",
    });
  });
});

describe("inline shorthand precedence", () => {
  test.each([
    ["after", {padding: "4px", paddingTop: 20}],
    ["before", {paddingTop: 20, padding: "4px"}],
  ])("an explicit longhand %s the shorthand wins", (_order, style) => {
    expect(resolveInlineStyleValues(style)).toEqual({paddingTop: 20, paddingRight: 4, paddingBottom: 4, paddingLeft: 4});
  });

  test("an explicit border color wins over the border shorthand's color", () => {
    expect(resolveInlineStyleValues({borderTopColor: "blue", borderTop: "1px solid red"})).toEqual({
      borderTopColor: "blue",
      borderTopWidth: 1,
      borderTopStyle: "solid",
    });
  });

  test("an undefined longhand does not block the shorthand", () => {
    expect(resolveInlineStyleValues({padding: "4px", paddingTop: undefined})).toEqual({
      paddingTop: 4,
      paddingRight: 4,
      paddingBottom: 4,
      paddingLeft: 4,
    });
  });

  test("a more specific shorthand in the same style keeps its sides", () => {
    expect(resolveInlineStyleValues({padding: "4px", paddingX: 10})).toEqual({
      paddingTop: 4,
      paddingBottom: 4,
      paddingX: 10,
    });
  });

  test("a broader shorthand does not block a side shorthand", () => {
    expect(resolveInlineStyleValues({border: "1px solid red", borderTop: "3px dotted blue"})).toEqual({
      borderWidth: 1,
      borderStyle: "solid",
      borderColor: "red",
      borderTopWidth: 3,
      borderTopStyle: "dotted",
      borderTopColor: "blue",
    });
  });

  test("an inline border clears the class's side width", () => {
    expect(buildPropsForHost({className: "side", style: {border: "1px solid red"}})).toEqual({
      borderWidth: 1,
      borderStyle: "solid",
      borderColor: "red",
    });
  });

  test("an inline padding clears the class's axis padding", () => {
    expect(buildPropsForHost({className: "px", style: {padding: "4px"}})).toEqual({
      paddingTop: 4,
      paddingRight: 4,
      paddingBottom: 4,
      paddingLeft: 4,
    });
  });

  test("an undefined inline shorthand leaves class longhands alone", () => {
    expect(buildPropsForHost({className: "px", style: {padding: undefined}})).toEqual({
      paddingX: 16,
    });
  });
});
