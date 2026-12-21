import {describe, expect, spyOn, test} from "bun:test";
import {resetDevWarnings} from "../src/reconciler/style/diagnostics.js";
import coerceCssValue from "../src/reconciler/style/value-coercion.js";

describe("coerceCssValue", () => {
  test("keeps a unitless calc result unitless on a property that takes numbers", () => {
    expect(coerceCssValue("zIndex", "calc(1 + 2)")).toBe("3");
    expect(coerceCssValue("lineHeight", "calc(1.5 * 1)")).toBe("1.5");
  });

  test("adds px to a calc length on a property that takes strings", () => {
    expect(coerceCssValue("borderSpacing", "calc(2px * 2)")).toBe("4px");
  });

  test("drops a bare percent sign on a number-only property", () => {
    expect(coerceCssValue("opacity", "%")).toBeUndefined();
  });

  test("reads a percent on a number-only property as a fraction", () => {
    expect(coerceCssValue("opacity", "40%")).toBe(0.4);
  });
});

describe("unresolvable calc warnings", () => {
  test("warn again for the same property after the dev warnings reset", () => {
    resetDevWarnings();
    const warned = spyOn(console, "warn").mockImplementation(() => {});
    coerceCssValue("letterSpacing", "calc(100% - 3px)");
    resetDevWarnings();
    coerceCssValue("letterSpacing", "calc(100% - 3px)");
    const calls = warned.mock.calls.length;
    warned.mockRestore();

    expect(calls).toBe(2);
  });
});
