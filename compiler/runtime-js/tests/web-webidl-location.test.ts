import {afterEach, describe, expect, test} from "bun:test";

import performanceNow from "../src/globals/webidl/clock.js";
import {locationHref, withoutFragment} from "../src/globals/webidl/location.js";
import {withGlobal} from "./support/global-override.js";

const globals = globalThis as Record<string, unknown>;

describe("withoutFragment", () => {
  test("cuts at the first #", () => {
    expect(withoutFragment("https://a.test/p?q#frag#more")).toBe("https://a.test/p?q");
  });

  test("keeps a URL without a fragment", () => {
    expect(withoutFragment("https://a.test/p")).toBe("https://a.test/p");
  });
});

describe("locationHref", () => {
  afterEach(() => {
    delete globals.location;
  });

  test("is undefined without a location", () => {
    expect(locationHref()).toBeUndefined();
  });

  test("returns a string href", () => {
    globals.location = {href: "app://home"};
    expect(locationHref()).toBe("app://home");
  });

  test("ignores an href that is not a string", () => {
    globals.location = {href: 5};
    expect(locationHref()).toBeUndefined();
  });
});

describe("performanceNow", () => {
  test("uses performance.now", () => {
    withGlobal("performance", {now: () => 42}, () => {
      expect(performanceNow()).toBe(42);
    });
  });

  test("falls back to Date.now without performance", () => {
    withGlobal("performance", undefined, () => {
      expect(Math.abs(performanceNow() - Date.now())).toBeLessThan(1000);
    });
  });
});
