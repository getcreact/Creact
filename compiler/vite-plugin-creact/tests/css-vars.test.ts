import {describe, expect, test} from "bun:test";

import {createAccumulator, styleOf} from "./support/extract";

describe(":root variables resolved at build time", () => {
  test("a var(--name) color resolves to its hex", () => {
    expect(styleOf(":root { --theme-accent: #3366aa; } .x { color: var(--theme-accent); }")).toEqual({color: "#3366aa"});
  });

  test("rgb(var(--rgb) / alpha) resolves to hex with alpha", () => {
    expect(styleOf(":root { --rgb: 51 102 170; } .x { background-color: rgb(var(--rgb) / 0.5); }")).toEqual({backgroundColor: "#3366aa80"});
  });

  test("rgb(var(--rgb)) without alpha resolves to the base hex", () => {
    expect(styleOf(":root { --rgb: 51 102 170; } .x { color: rgb(var(--rgb)); }")).toEqual({color: "#3366aa"});
  });

  test("a var chained through another var resolves to the final hex", () => {
    expect(styleOf(":root { --base: #aabbcc; --derived: var(--base); } .x { color: var(--derived); }")).toEqual({color: "#aabbcc"});
  });

  test("a length var resolves to a number", () => {
    expect(styleOf(":root { --gap: 24px; } .x { gap: var(--gap); }")).toEqual({gap: 24});
  });

  test("vars persist across separate ingest calls", () => {
    const accumulator = createAccumulator();
    accumulator.ingest(":root { --theme-accent: #3366aa; }", "tokens.css");
    accumulator.ingest(".x { color: var(--theme-accent); }", "app.css");

    expect(accumulator.snapshot().x).toEqual({color: "#3366aa"});
  });
});
