import {describe, expect, test} from "bun:test";

import {compileDeclarations} from "./support/declaration-diagnostics";

function transformOf(value: string): unknown {
  return compileDeclarations(`transform: ${value}`).style.transform;
}

describe("2D transform functions", () => {
  test.each([
    ["rotate(-8deg) scale(0.95)", "rotate(-8deg) scale(0.95, 0.95)"],
    ["translate(10px, 20px)", "translate(10px, 20px)"],
    ["matrix(1, 0, 0, 1, 5, 5)", "matrix(1, 0, 0, 1, 5, 5)"],
  ])("%s is kept", (value, expected) => {
    expect(transformOf(value)).toBe(expected);
  });

  test.each([
    ["translateX(1rem)", "translateX(16px)"],
    ["translate(1.5pt, 10vh)", "translate(2px, 72px)"],
    ["translateX(calc(1rem + 2px))", "translateX(18px)"],
  ])("%s resolves its lengths to px", (value, expected) => {
    expect(transformOf(value)).toBe(expected);
  });

  test("em resolves against the rule's own font-size", () => {
    expect(compileDeclarations("font-size: 10px; transform: translateY(2em)").style.transform).toBe("translateY(20px)");
  });

  test.each([
    ["translateX(50%)", "translateX(50%)"],
    ["translate(-50%, 25%)", "translate(-50%, 25%)"],
    ["translateX(calc(50% + 1rem))", "translateX(calc(50% + 16px))"],
    ["translateY(calc(100% - 4px))", "translateY(calc(100% - 4px))"],
  ])("%s keeps its percentage for the runtime to resolve", (value, expected) => {
    expect(transformOf(value)).toBe(expected);
  });

  test.each([
    ["skew(10deg, 5deg)", "skew(10deg, 5deg)"],
    ["skew(10deg)", "skew(10deg, 0deg)"],
    ["skewX(3deg)", "skewX(3deg)"],
    ["skewY(0.5turn)", "skewY(180deg)"],
    ["skewX(0)", "none"],
  ])("%s becomes %s", (value, expected) => {
    expect(transformOf(value)).toBe(expected);
  });
});

describe("3D transform functions", () => {
  test.each([
    ["translate3d(1px, 2px, 0)", "translate(1px, 2px)"],
    ["translateZ(0)", "none"],
    ["translateZ(0) rotate(5deg)", "rotate(5deg)"],
    ["scale3d(2, 3, 1)", "scale(2, 3)"],
    ["scaleZ(1) scale(2)", "scale(2, 2)"],
    ["rotateZ(30deg)", "rotate(30deg)"],
    ["rotate3d(0, 0, 1, 30deg)", "rotate(30deg)"],
    ["rotate3d(0, 0, -1, 10deg)", "rotate(-10deg)"],
    ["matrix3d(1,0,0,0,0,1,0,0,0,0,1,0,5,6,0,1)", "matrix(1, 0, 0, 1, 5, 6)"],
  ])("%s has a 2D form, %s", (value, expected) => {
    expect(transformOf(value)).toBe(expected);
  });

  test.each([
    "translate3d(1px, 2px, 3px)",
    "translateZ(4px)",
    "scale3d(1, 1, 2)",
    "rotateX(10deg)",
    "rotate3d(1, 0, 0, 10deg)",
    "matrix3d(1,0,0,0,0,1,0,0,0,0,1,0.1,5,6,0,1)",
    "perspective(100px)",
    "rotate(10deg) rotateX(4deg)",
  ])("%s drops the whole declaration", (value) => {
    expect(compileDeclarations(`transform: ${value}`)).toEqual({
      style: {},
      diagnostics: ["dropped: transform: unsupported transform function [transform]"],
    });
  });
});

describe("perspective(none)", () => {
  test("alone is none", () => {
    expect(compileDeclarations("transform: perspective(none)")).toEqual({style: {transform: "none"}, diagnostics: []});
  });

  test("next to other functions is left out", () => {
    expect(compileDeclarations("transform: perspective( none ) rotate(10deg)")).toEqual({style: {transform: "rotate(10deg)"}, diagnostics: []});
  });
});

test("transform-origin keywords become percentages", () => {
  expect(compileDeclarations("transform-origin: top left").style).toEqual({transformOrigin: "0% 0%"});
});
