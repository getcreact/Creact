import {describe, expect, test} from "bun:test";

import {firstListItem} from "../src/emit/timing-fields";
import {compileDeclarations} from "./support/declaration-diagnostics";

function easing(value: string): unknown {
  return compileDeclarations(`transition-timing-function: ${value}`).style.transitionTimingFunction;
}

describe("easing text", () => {
  test.each(["linear", "ease", "ease-in", "ease-out", "ease-in-out"])("the %s keyword passes through", (keyword) => {
    expect(easing(keyword)).toBe(keyword);
  });

  test.each([
    ["step-start", "steps(1, jump-start)"],
    ["step-end", "steps(1)"],
  ])("%s becomes %s", (keyword, expected) => {
    expect(easing(keyword)).toBe(expected);
  });

  test("cubic-bezier() uses comma-space separators", () => {
    expect(easing("cubic-bezier(.4,0,.2,1)")).toBe("cubic-bezier(0.4, 0, 0.2, 1)");
  });

  test.each([
    ["steps(4)", "steps(4)"],
    ["steps(4, jump-end)", "steps(4)"],
    ["steps(4, end)", "steps(4)"],
    ["steps(4, start)", "steps(4, jump-start)"],
    ["steps(4, jump-start)", "steps(4, jump-start)"],
    ["steps(4, jump-none)", "steps(4, jump-none)"],
    ["steps(4, jump-both)", "steps(4, jump-both)"],
  ])("%s becomes %s", (value, expected) => {
    expect(easing(value)).toBe(expected);
  });

  test.each([
    ["linear(0, 0.25 75%, 1)", "linear(0, 0.25 75%, 1)"],
    ["linear(0, .5 25% 75%, 1)", "linear(0, 0.5 25% 75%, 1)"],
    ["linear(0, 0.25, 1)", "linear(0, 0.25, 1)"],
    ["linear(0, 25% 0.5, 1)", "linear(0, 0.5 25%, 1)"],
    ["linear(0, 25% 50% 0.5, 1)", "linear(0, 0.5 25% 50%, 1)"],
  ])("%s is written as %s", (value, expected) => {
    expect(easing(value)).toBe(expected);
  });

  test.each([
    ["steps(3), step-start, linear(0, .5 25% 75%, 1)", "steps(3), steps(1, jump-start), linear(0, 0.5 25% 75%, 1)"],
    ["linear(0, 1), ease, linear(1, 0)", "linear(0, 1), ease, linear(1, 0)"],
  ])("the list %s keeps every entry in order", (value, expected) => {
    expect(easing(value)).toBe(expected);
  });
});

describe("invalid easings", () => {
  test.each(["foo", "linear(0)", "linear(a, b)", "bounce(2)"])("%s is dropped, never turned into ease", (value) => {
    expect(compileDeclarations(`transition-timing-function: ${value}`)).toEqual({
      style: {},
      diagnostics: [`dropped: transition-timing-function: ${value} [unsupported-value]`],
    });
  });

  test.each(["steps(1, jump-none)", "steps(0)"])("%s has a step count its position cannot take", (value) => {
    expect(compileDeclarations(`transition-timing-function: ${value}`)).toEqual({
      style: {},
      diagnostics: ["dropped: transition-timing-function: unsupported value [transition]"],
    });
  });
});

describe("firstListItem", () => {
  test.each([
    ["ease, linear", "ease"],
    ["cubic-bezier(0, 0, 1, 1), ease", "cubic-bezier(0, 0, 1, 1)"],
    ["  ease  ", "ease"],
    ["", ""],
  ])("%p starts with %p", (text, first) => {
    expect(firstListItem(text)).toBe(first);
  });
});
