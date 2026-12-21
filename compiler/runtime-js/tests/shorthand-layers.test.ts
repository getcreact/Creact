import {describe, expect, test} from "bun:test";

import {buildPropsForHost} from "../src/reconciler/style/element-style.js";
import {installStyleGlobalsPerTest} from "./support/style-globals.js";

installStyleGlobalsPerTest({
  styles: {
    pl: {paddingLeft: 24},
    p: {paddingX: 16, paddingY: 16, _important: ["paddingX", "paddingY"]},
    border: {borderTopWidth: 5},
  },
});

describe("shorthands across class, inline and !important layers", () => {
  test("an inline shorthand clears the class longhands it covers", () => {
    expect(buildPropsForHost({className: "pl", style: {padding: 4}})).toEqual({padding: 4});
  });

  test("an !important class shorthand clears the inline longhands it covers", () => {
    expect(buildPropsForHost({className: "p", style: {paddingLeft: 3, color: "red"}})).toEqual({
      paddingX: 16,
      paddingY: 16,
      color: "red",
    });
  });

  test("a shorthand and its longhand in the same inline style both stay", () => {
    expect(buildPropsForHost({style: {padding: 2, paddingTop: 9}})).toEqual({
      padding: 2,
      paddingTop: 9,
    });
  });

  test("an inline border width clears the class's side width", () => {
    expect(buildPropsForHost({className: "border", style: {borderWidth: 1}})).toEqual({
      borderWidth: 1,
    });
  });
});
