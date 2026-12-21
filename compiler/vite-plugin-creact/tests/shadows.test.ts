import {describe, expect, test} from "bun:test";

import {compileDeclarations} from "./support/declaration-diagnostics";

describe("box-shadow", () => {
  test("writes the spread and a hex color", () => {
    expect(compileDeclarations("box-shadow: 0 8px 24px rgba(0,0,0,0.55)").style).toEqual({boxShadow: "0px 8px 24px 0px #0000008c"});
  });

  test("joins stacked shadows with commas", () => {
    expect(compileDeclarations("box-shadow: 0 1px 2px #000, 0 8px 24px rgba(0,0,0,0.5)").style).toEqual({
      boxShadow: "0px 1px 2px 0px #000000, 0px 8px 24px 0px #00000080",
    });
  });

  test("keeps inset", () => {
    expect(compileDeclarations("box-shadow: inset 0 2px 4px #000").style).toEqual({boxShadow: "inset 0px 2px 4px 0px #000000"});
  });

  test("converts rem lengths to px", () => {
    expect(compileDeclarations("box-shadow: 0 1rem 0.5rem #000").style).toEqual({boxShadow: "0px 16px 8px 0px #000000"});
  });

  test("writes a missing blur and spread as 0px", () => {
    expect(compileDeclarations("box-shadow: 1px 2px red").style).toEqual({boxShadow: "1px 2px 0px 0px #ff0000"});
  });

  test("keeps exactly 8 shadows", () => {
    const shadows = Array.from({length: 8}, (_, index) => `${index}px 0 0 red`);

    expect(compileDeclarations(`box-shadow: ${shadows.join(", ")}`)).toEqual({
      style: {boxShadow: shadows.map((_, index) => `${index}px 0px 0px 0px #ff0000`).join(", ")},
      diagnostics: [],
    });
  });
});

describe("text-shadow", () => {
  test("has no spread", () => {
    expect(compileDeclarations("text-shadow: 0 2px 6px rgba(0,0,0,0.8)").style).toEqual({textShadow: "0px 2px 6px #000000cc"});
  });

  test("writes a missing blur as 0px", () => {
    expect(compileDeclarations("text-shadow: 1px 2px red").style).toEqual({textShadow: "1px 2px 0px #ff0000"});
  });
});
