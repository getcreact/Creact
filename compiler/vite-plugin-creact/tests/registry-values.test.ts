import {describe, expect, test} from "bun:test";

import {declarationsStyle, declarationsSummary} from "./support/extract";

const ONE_DROPPED = "dropped 1 unsupported features (1 unsupported values)";

const KEPT: readonly (readonly [string, Record<string, string | number>])[] = [
  ["transform-origin: center", {transformOrigin: "50% 50%"}],
  ["transform-origin: bottom", {transformOrigin: "50% 100%"}],
  ["transform-origin: 10px 20%", {transformOrigin: "10px 20%"}],
  ["transform-origin: center top 0px", {transformOrigin: "50% 0%"}],
  ["rotate: 0 0 0 45deg", {rotate: "0deg"}],
  ["scale: 50%", {scale: "0.5"}],
  ["scale: none", {scale: "none"}],
  ["scale: 2 2 1", {scale: "2"}],
  ["translate: calc(10px + 5%) 0", {translate: "calc(5% + 10px) 0px"}],
  ["line-clamp: none", {lineClamp: "none"}],
  ["scrollbar-color: auto", {scrollbarColor: "auto"}],
  ["scrollbar-color: rgb(0 0 0) #fff", {scrollbarColor: "#000000 #ffffff"}],
  ["overscroll-behavior-x: contain", {overscrollBehaviorX: "contain"}],
  ["outline-offset: 0", {outlineOffset: 0}],
  ["outline: thick double", {outlineStyle: "double", outlineWidth: 5, outlineColor: "currentColor"}],
  [
    "text-decoration: underline overline",
    {
      textDecorationLine: "underline overline",
      textDecorationStyle: "solid",
      textDecorationColor: "currentColor",
      textDecorationThickness: "auto",
    },
  ],
  ["text-decoration-thickness: 10%", {textDecorationThickness: "10%"}],
];

const DROPPED = [
  "transform-origin: left 20% top 10px",
  "line-clamp: 0",
  "line-clamp: -2",
  "line-clamp: 1.5",
  "object-fit: stretch",
  "isolation: none",
  "scrollbar-color: red",
  "scrollbar-width: wide",
  "scroll-behavior: fast",
  "overscroll-behavior: auto contain none",
  "overscroll-behavior: contain banana",
  "overscroll-behavior-y: banana",
  "outline-offset: 1px 2px",
];

describe("registry values", () => {
  test.each(KEPT)("%s is emitted without a drop summary", (declaration, style) => {
    expect(declarationsStyle(declaration)).toEqual(style);
    expect(declarationsSummary(declaration)).toBeNull();
  });

  test.each(DROPPED)("%s is dropped and counted", (declaration) => {
    expect(declarationsStyle(declaration)).toEqual({});
    expect(declarationsSummary(declaration)).toBe(ONE_DROPPED);
  });

  test.each(["transform-origin: left top 10px", "transform-origin: top left 10px"])("%s keeps x and y and counts the z length as dropped", (declaration) => {
    expect(declarationsStyle(declaration)).toEqual({transformOrigin: "0% 0%"});
    expect(declarationsSummary(declaration)).toBe(ONE_DROPPED);
  });
});
