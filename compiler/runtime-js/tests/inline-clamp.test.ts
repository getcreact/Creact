import {afterEach, beforeEach, describe, expect, type Mock, spyOn, test} from "bun:test";

import {invalidateVarCache} from "../src/reconciler/style/invalidation.js";
import {resolveInlineStyleValues} from "../src/reconciler/style/inline-style.js";
import {installStyleGlobalsPerTest} from "./support/style-globals.js";

installStyleGlobalsPerTest({vars: {"cr-min": "56px", "cr-max": "130px"}});

describe("resolveInlineStyleValues with clamp()", () => {
  test("clamp(min, preferred-px, max) returns preferred px as a number", () => {
    expect(resolveInlineStyleValues({fontSize: "clamp(56px, 90px, 130px)"})).toEqual({fontSize: 90});
  });

  test("clamp resolves a viewport-unit preferred value", () => {
    expect(resolveInlineStyleValues({fontSize: "clamp(56px, 8vw, 130px)"})).toEqual({fontSize: 102.4});
  });

  test("clamp resolves when every arm is a viewport unit", () => {
    expect(resolveInlineStyleValues({fontSize: "clamp(8vw, 9vw, 10vw)"}).fontSize).toBeCloseTo(115.2, 5);
  });

  test("clamp arguments may contain nested var() that resolves to px", () => {
    expect(resolveInlineStyleValues({fontSize: "clamp(var(--cr-min), 72px, var(--cr-max))"})).toEqual({fontSize: 72});
  });

  test("a malformed clamp is dropped, not passed through", () => {
    expect(resolveInlineStyleValues({fontSize: "clamp(56px, 90px)"})).toEqual({});
  });
});

describe("unresolvable calc() on non-layout numeric props", () => {
  let warned: Mock<typeof console.warn>;

  beforeEach(() => {
    warned = spyOn(console, "warn").mockImplementation(() => {});
  });

  afterEach(() => {
    warned.mockRestore();
  });

  test("a mixed percent and px calc is dropped with one warning naming the value", () => {
    expect(resolveInlineStyleValues({letterSpacing: "calc(100% - 17px)"})).toEqual({});
    invalidateVarCache();
    expect(resolveInlineStyleValues({letterSpacing: "calc(100% - 17px)"})).toEqual({});

    expect(warned).toHaveBeenCalledTimes(1);
    expect(warned.mock.calls[0]?.join(" ")).toContain("calc(100% - 17px)");
  });

  test("an animated unresolvable calc warns once per property, not once per frame", () => {
    for (let px = 0; px < 50; px++) {
      resolveInlineStyleValues({outlineWidth: `calc(100% - ${px}px)`});
      invalidateVarCache();
    }

    expect(warned).toHaveBeenCalledTimes(1);
  });
});

describe("calc() on layout lengths", () => {
  test.each([
    ["width", "calc(100% - 17px)", "calc(100% - 17px)"],
    ["paddingLeft", "calc(5% + 2px)", "calc(5% + 2px)"],
    ["top", "calc(50% - 1px)", "calc(50% - 1px)"],
    ["rowGap", "calc(10px + 5%)", "calc(5% + 10px)"],
    ["flexBasis", "calc((100% - 16px) / 2)", "calc(50% - 8px)"],
  ])("%s keeps both parts of %s as %s", (prop, value, expected) => {
    expect(resolveInlineStyleValues({[prop]: value})).toEqual({[prop]: expected});
  });

  test("a calc whose px part cancels collapses to a percent", () => {
    expect(resolveInlineStyleValues({width: "calc(50% + 10px - 10px)"})).toEqual({width: "50%"});
  });

  test("a calc whose percent part cancels collapses to px", () => {
    expect(resolveInlineStyleValues({width: "calc(10px + 5% - 5%)"})).toEqual({width: 10});
  });
});

describe("relative font sizes", () => {
  test.each([
    ["2em", "200%"],
    ["150%", "150%"],
    ["calc(1em + 2px)", "calc(100% + 2px)"],
  ])("%s stays relative to the parent as %s", (fontSize, expected) => {
    expect(resolveInlineStyleValues({fontSize})).toEqual({fontSize: expected});
  });

  test.each([
    ["1.5rem", 24],
    ["12px", 12],
  ])("%s resolves to %d pixels", (fontSize, expected) => {
    expect(resolveInlineStyleValues({fontSize})).toEqual({fontSize: expected});
  });
});
