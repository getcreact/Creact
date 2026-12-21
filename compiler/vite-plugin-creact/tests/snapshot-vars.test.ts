import {describe, expect, test} from "bun:test";

import {varsOf} from "./support/extract";

describe("the exported :root variable table", () => {
  test("keys drop the leading -- and hex colors are kept", () => {
    expect(varsOf(":root { --theme-accent: #3366aa; --theme-bg: #101418; }")).toEqual({"theme-accent": "#3366aa", "theme-bg": "#101418"});
  });

  test("short hex colors are expanded", () => {
    expect(varsOf(":root { --foo: #abc; }")).toEqual({foo: "#aabbcc"});
  });

  test("a percentage keeps its authored scale", () => {
    expect(varsOf(":root { --w: 40%; --half: 50%; }")).toEqual({w: "40%", half: "50%"});
  });

  test("a percentage nested in a function keeps its authored scale", () => {
    expect(varsOf(":root { --pad: calc(100% - 4px); }")).toEqual({pad: "calc(100% - 4px)"});
  });

  test("a px length keeps its unit", () => {
    expect(varsOf(":root { --cr-pad: 16px; }")).toEqual({"cr-pad": "16px"});
  });

  test("a var reference resolves to the value it points at", () => {
    expect(varsOf(":root { --base: #aabbcc; --derived: var(--base); }")).toEqual({base: "#aabbcc", derived: "#aabbcc"});
  });

  test("a space-separated number triple is kept as written", () => {
    expect(varsOf(":root { --theme-rgb: 51 102 170; }")).toEqual({"theme-rgb": "51 102 170"});
  });

  test("rgb(var(--rgb) / alpha) is flattened into hex with alpha", () => {
    expect(varsOf(":root { --rgb: 51 102 170; --tinted: rgb(var(--rgb) / 0.5); }")).toEqual({rgb: "51 102 170", tinted: "#3366aa80"});
  });
});
