import {describe, expect, test} from "bun:test";

import {compileCss, compileDeclarations} from "./support/declaration-diagnostics";
import {declarationsSummary, styleOf} from "./support/extract";

describe("transition shorthand", () => {
  test("expands to every longhand", () => {
    expect(styleOf(".x{transition: opacity 200ms ease-out, transform 1s 50ms}")).toEqual({
      transitionProperty: "opacity, transform",
      transitionDuration: "200ms, 1s",
      transitionTimingFunction: "ease-out, ease",
      transitionDelay: "0s, 50ms",
    });
  });

  test("fills the missing fields of each item", () => {
    expect(styleOf(".x{transition: opacity 1s, color}")).toEqual({
      transitionProperty: "opacity, color",
      transitionDuration: "1s, 0s",
      transitionTimingFunction: "ease, ease",
      transitionDelay: "0s, 0s",
    });
  });

  test("none stays none", () => {
    expect(styleOf(".x{transition: none}")).toEqual({transitionProperty: "none", transitionDuration: "0s", transitionTimingFunction: "ease", transitionDelay: "0s"});
  });

  test("keeps steps() and linear() items next to the rest of the list", () => {
    expect(styleOf(".x{transition: opacity 200ms steps(4, jump-start), transform 1s linear(0, 0.25 75%, 1)}")).toEqual({
      transitionProperty: "opacity, transform",
      transitionDuration: "200ms, 1s",
      transitionTimingFunction: "steps(4, jump-start), linear(0, 0.25 75%, 1)",
      transitionDelay: "0s, 0s",
    });
  });

  test("a var() holding a linear() easing expands after var expansion", () => {
    expect(compileCss(":root{--t: opacity 1s linear(0, 1)} .x{transition: var(--t)}")).toEqual({
      style: {transitionProperty: "opacity", transitionDuration: "1s", transitionTimingFunction: "linear(0, 1)", transitionDelay: "0s"},
      diagnostics: [],
    });
  });

  test.each(["opacity 1s foo", "opacity 1s linear(0, a, 1)"])("an invalid easing in %s drops the whole shorthand once", (value) => {
    expect(compileDeclarations(`transition: ${value}`)).toEqual({
      style: {},
      diagnostics: [`dropped: transition: ${value} [unsupported-value]`],
    });
  });
});

describe("animation shorthand", () => {
  test("expands to every longhand, play state included", () => {
    expect(styleOf(".x{animation: spin 1s linear infinite paused, pulse 2s 2.5 alternate}")).toEqual({
      animationName: "spin, pulse",
      animationDuration: "1s, 2s",
      animationTimingFunction: "linear, ease",
      animationDelay: "0s, 0s",
      animationIterationCount: "infinite, 2.5",
      animationDirection: "normal, alternate",
      animationFillMode: "none, none",
      animationPlayState: "paused, running",
    });
  });

  test("keeps a linear() easing", () => {
    expect(styleOf(".x{animation: spin 1s linear(0, 1) infinite}")).toEqual({
      animationName: "spin",
      animationDuration: "1s",
      animationTimingFunction: "linear(0, 1)",
      animationDelay: "0s",
      animationIterationCount: "infinite",
      animationDirection: "normal",
      animationFillMode: "none",
      animationPlayState: "running",
    });
  });

  test("none stays none", () => {
    expect(styleOf(".x{animation: none}")).toEqual({
      animationName: "none",
      animationDuration: "0s",
      animationTimingFunction: "ease",
      animationDelay: "0s",
      animationIterationCount: "1",
      animationDirection: "normal",
      animationFillMode: "none",
      animationPlayState: "running",
    });
  });
});

describe("longhands", () => {
  test("each one is emitted under its own key", () => {
    expect(
      compileDeclarations(`
        transition-property: color;
        transition-duration: 1s;
        transition-delay: 2s;
        transition-timing-function: linear;
        animation-name: spin;
        animation-duration: 1s;
        animation-delay: 1s;
        animation-timing-function: ease-in;
        animation-iteration-count: 2;
        animation-direction: reverse;
        animation-fill-mode: both;
        animation-play-state: paused;
      `),
    ).toEqual({
      style: {
        transitionProperty: "color",
        transitionDuration: "1s",
        transitionDelay: "2s",
        transitionTimingFunction: "linear",
        animationName: "spin",
        animationDuration: "1s",
        animationDelay: "1s",
        animationTimingFunction: "ease-in",
        animationIterationCount: "2",
        animationDirection: "reverse",
        animationFillMode: "both",
        animationPlayState: "paused",
      },
      diagnostics: [],
    });
  });

  test("animation-name: none stays none", () => {
    expect(styleOf(".x{animation-name: none}")).toEqual({animationName: "none"});
  });

  test("animation-play-state keeps its list", () => {
    expect(styleOf(".x{animation-play-state: paused, running}")).toEqual({animationPlayState: "paused, running"});
  });

  test("a negative iteration count is dropped", () => {
    expect(compileDeclarations("animation-iteration-count: -1")).toEqual({
      style: {},
      diagnostics: ["dropped: animation-iteration-count: unsupported value [animation]"],
    });
  });

  test("longhands reading undefined vars are each reported", () => {
    const declarations = `
      transition-property: var(--p);
      transition-duration: var(--d);
      transition-delay: var(--dl);
      transition-timing-function: var(--tf);
      animation-name: var(--n);
      animation-duration: var(--ad);
      animation-delay: var(--adl);
      animation-timing-function: var(--atf);
      animation-iteration-count: var(--ic);
      animation-direction: var(--dir);
      animation-fill-mode: var(--fm);
      animation-play-state: var(--ps);
    `;

    expect(compileDeclarations(declarations).style).toEqual({});
    expect(declarationsSummary(declarations)).toBe("dropped 12 unsupported features (12 unresolved variables)");
  });
});
