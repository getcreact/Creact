import {describe, expect, test} from "bun:test";

import {extract} from "./support/extract";
import {BLACK_RULE, nestedQueryKeys, queryKeys} from "./support/media-keys";

describe("feature atoms", () => {
  test.each([
    "(hover: hover)",
    "(hover: none)",
    "(pointer: coarse)",
    "(any-pointer: fine)",
    "(any-hover: none)",
    "(hover)",
    "(prefers-reduced-motion: reduce)",
    "(prefers-contrast: more)",
    "(prefers-contrast)",
    "(prefers-contrast: custom)",
    "(forced-colors: active)",
    "(prefers-reduced-transparency: reduce)",
    "(prefers-color-scheme: dark)",
    "(orientation: portrait)",
    "(min-aspect-ratio: 16/9)",
    "(aspect-ratio: 16/9)",
    "(min-resolution: 2dppx)",
    "(resolution: 2dppx)",
  ])("%s is kept as its own key", (query) => {
    expect(queryKeys(query)).toEqual([query]);
  });

  test("an interaction feature is left to the runtime instead of baked into the class", () => {
    expect(extract(`@media (hover: hover) ${BLACK_RULE}`).styles.a).toBeUndefined();
  });

  test.each([
    ["(aspect-ratio <= 4/3)", "(max-aspect-ratio: 4/3)"],
    ["(aspect-ratio > 1/1)", "(not (max-aspect-ratio: 1/1))"],
    ["(1/1 <= aspect-ratio < 2/1)", "(min-aspect-ratio: 1/1) and (not (min-aspect-ratio: 2/1))"],
    ["(min-aspect-ratio: 1.5)", "(min-aspect-ratio: 1.5/1)"],
    ["(resolution >= 192dpi)", "(min-resolution: 2dppx)"],
    ["(max-resolution: 1.5x)", "(max-resolution: 1.5dppx)"],
    ["(min-resolution: 96dpcm)", "(min-resolution: 2.54dppx)"],
  ])("%s normalizes to %s", (query, key) => {
    expect(queryKeys(query)).toEqual([key]);
  });

  test.each([
    ["(hover: hover) and (min-width: 5px)", "(min-width: 5px) and (hover: hover)"],
    ["(prefers-color-scheme: light) and (min-width: 5px)", "(min-width: 5px) and (prefers-color-scheme: light)"],
  ])("%s puts the atom after the size bounds", (query, key) => {
    expect(queryKeys(query)).toEqual([key]);
  });
});

describe("feature atoms under not, or and and", () => {
  test.each([
    ["not (hover: hover)", ["(not (hover: hover))"]],
    ["(min-width: 5px) and (not (hover))", ["(min-width: 5px) and (not (hover))"]],
    ["not ((pointer: coarse) and (max-width: 600px))", ["(min-width: 600.02px)", "(not (pointer: coarse))"]],
    ["not screen and (hover: none)", ["(not (hover: none))"]],
    ["not (not (hover))", ["(hover)"]],
    ["not ((hover: none) or (max-width: 400px))", ["(min-width: 400.02px) and (not (hover: none))"]],
  ])("%s negates every atom and bound", (query, keys) => {
    expect(queryKeys(query)).toEqual(keys);
  });

  test.each([
    ["(hover: none) or (pointer: coarse)", ["(hover: none)", "(pointer: coarse)"]],
    ["(hover: none), (max-width: 400px)", ["(hover: none)", "(max-width: 400px)"]],
  ])("%s becomes one key per branch", (query, keys) => {
    expect(queryKeys(query)).toEqual(keys);
  });

  test("and distributes over a nested or", () => {
    expect(queryKeys("(hover: hover) and ((min-width: 5px) or (pointer: fine))")).toEqual(["(min-width: 5px) and (hover: hover)", "(hover: hover) and (pointer: fine)"]);
  });
});

describe("nested feature atoms", () => {
  test.each([
    ["(hover: hover)", "(hover: none)"],
    ["(hover)", "not (hover)"],
    ["(prefers-color-scheme: light)", "(prefers-color-scheme: dark)"],
  ])("%s inside %s never applies", (outer, inner) => {
    expect(nestedQueryKeys(outer, inner)).toEqual([]);
  });

  test("two any-pointer values can both hold", () => {
    expect(nestedQueryKeys("(any-pointer: fine)", "(any-pointer: coarse)")).toEqual(["(any-pointer: coarse) and (any-pointer: fine)"]);
  });

  test.each([
    ["(hover)", "(hover: none)"],
    ["(pointer: none)", "(pointer)"],
    ["(any-pointer)", "(any-pointer: none)"],
    ["(any-hover)", "(any-hover: none)"],
    ["(forced-colors)", "(forced-colors: none)"],
    ["(prefers-reduced-motion)", "(prefers-reduced-motion: no-preference)"],
    ["(prefers-contrast: no-preference)", "(prefers-contrast)"],
  ])("the boolean %s contradicts %s", (outer, inner) => {
    expect(nestedQueryKeys(outer, inner)).toEqual([]);
  });

  test.each([
    ["not (hover)", "(hover: hover)"],
    ["(pointer: coarse)", "not (pointer)"],
    ["not (any-pointer)", "(any-pointer: fine)"],
    ["not (prefers-contrast)", "(prefers-contrast: more)"],
    ["not (hover: none)", "not (hover)"],
  ])("the negated boolean in %s contradicts %s", (outer, inner) => {
    expect(nestedQueryKeys(outer, inner)).toEqual([]);
  });

  test.each([
    ["(hover)", "(hover: hover)", "(hover) and (hover: hover)"],
    ["not (hover)", "(hover: none)", "(hover: none) and (not (hover))"],
    ["not (pointer: coarse)", "(pointer)", "(not (pointer: coarse)) and (pointer)"],
    ["(orientation)", "(orientation: portrait)", "(orientation) and (orientation: portrait)"],
  ])("%s next to the agreeing %s keeps both atoms", (outer, inner, key) => {
    expect(nestedQueryKeys(outer, inner)).toEqual([key]);
  });
});
