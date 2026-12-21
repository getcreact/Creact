import {describe, expect, test} from "bun:test";

import {extract, styleOf} from "./support/extract";

describe("transition shorthand", () => {
  test("keeps the property list instead of collapsing to all", () => {
    expect(styleOf(".x { transition: opacity 120ms ease, transform 120ms ease; }")).toEqual({
      transitionProperty: "opacity, transform",
      transitionDuration: "120ms, 120ms",
      transitionTimingFunction: "ease, ease",
      transitionDelay: "0s, 0s",
    });
  });

  test("keeps a single named property", () => {
    expect(styleOf(".x { transition: opacity 120ms ease 30ms; }")).toEqual({
      transitionProperty: "opacity",
      transitionDuration: "120ms",
      transitionTimingFunction: "ease",
      transitionDelay: "30ms",
    });
  });

  test("still emits all when the shorthand says all", () => {
    expect(styleOf(".x { transition: all 200ms linear; }")).toEqual({
      transitionProperty: "all",
      transitionDuration: "200ms",
      transitionTimingFunction: "linear",
      transitionDelay: "0s",
    });
  });
});

describe("transition longhands", () => {
  test("longhands in one rule are emitted as separate keys", () => {
    expect(styleOf(".x{transition-property:opacity,color;transition-timing-function:ease-in;transition-duration:150ms}")).toEqual({
      transitionProperty: "opacity, color",
      transitionTimingFunction: "ease-in",
      transitionDuration: "150ms",
    });
  });

  test("a longhand overrides one field of an earlier shorthand", () => {
    expect(styleOf(".x{transition:opacity 1s linear;transition-duration:200ms}")).toEqual({
      transitionProperty: "opacity",
      transitionDuration: "200ms",
      transitionTimingFunction: "linear",
      transitionDelay: "0s",
    });
  });

  test("a later shorthand resets earlier longhands", () => {
    expect(styleOf(".x{transition-duration:200ms;transition:opacity}")).toEqual({
      transitionProperty: "opacity",
      transitionDuration: "0s",
      transitionTimingFunction: "ease",
      transitionDelay: "0s",
    });
  });

  test("a lone duration is emitted on its own without warnings", () => {
    const result = extract(".x{transition-duration:300ms}");

    expect(result.styles.x).toEqual({transitionDuration: "300ms"});
    expect(result.warnings).toEqual([]);
  });
});

describe("animation longhands", () => {
  test("longhands in one rule are emitted as separate keys", () => {
    expect(styleOf(".x{animation-name:spin;animation-duration:1s;animation-timing-function:linear;animation-iteration-count:infinite}")).toEqual({
      animationName: "spin",
      animationDuration: "1s",
      animationTimingFunction: "linear",
      animationIterationCount: "infinite",
    });
  });
});
