import {describe, expect, test} from "bun:test";

import {computedStyle} from "./support/computed-style";
import {stylesOf} from "./support/extract";

const TAILWIND_V3 =
  ".transition{transition-property:color,background-color;transition-timing-function:cubic-bezier(.4,0,.2,1);transition-duration:150ms}.duration-300{transition-duration:300ms}.ease-out{transition-timing-function:cubic-bezier(0,0,.2,1)}";

describe("Tailwind-shaped transitions", () => {
  test.each([
    ["transition", {transitionProperty: "color, background-color", transitionTimingFunction: "cubic-bezier(0.4, 0, 0.2, 1)", transitionDuration: "150ms"}],
    ["duration-300", {transitionDuration: "300ms"}],
    ["ease-out", {transitionTimingFunction: "cubic-bezier(0, 0, 0.2, 1)"}],
  ])("the v3 %s class emits its own longhands", (className, style) => {
    expect(stylesOf(TAILWIND_V3)[className]).toMatchObject(style);
  });

  test("v4 var() fallbacks resolve to the default duration and easing", () => {
    const styles = stylesOf(`
      :root { --default-transition-duration: 150ms; --default-transition-timing-function: cubic-bezier(.4,0,.2,1); }
      .transition { transition-property: color, opacity; transition-timing-function: var(--tw-ease, var(--default-transition-timing-function)); transition-duration: var(--tw-duration, var(--default-transition-duration)); }
    `);

    expect(styles.transition).toEqual({
      transitionProperty: "color, opacity",
      transitionTimingFunction: "cubic-bezier(0.4, 0, 0.2, 1)",
      transitionDuration: "150ms",
    });
  });
});

describe("@starting-style", () => {
  test("a top-level block emits starting: keys on the class", () => {
    expect(stylesOf(".a { opacity: 1; transform: none; } @starting-style { .a { opacity: 0; transform: translateX(-100%); } }").a).toEqual({
      opacity: 1,
      transform: "none",
      "starting:opacity": 0,
      "starting:transform": "translateX(-100%)",
    });
  });

  test("a nested block emits starting: keys on its parent class", () => {
    expect(stylesOf(".a { opacity: 1; @starting-style { opacity: 0; } }").a).toEqual({opacity: 1, "starting:opacity": 0});
  });

  test("starting keys follow the ordinary cascade between rules", () => {
    expect(stylesOf("@starting-style { .a { opacity: 0; } } @starting-style { .a { opacity: 0.5; } }").a).toEqual({"starting:opacity": 0.5});
  });
});

describe("through the runtime class cascade", () => {
  test.each(["transition duration-300 ease-out", "ease-out duration-300 transition"])("%s merges per longhand", (className) => {
    expect(computedStyle(TAILWIND_V3, className)).toEqual({
      transitionProperty: "color, background-color",
      transitionDuration: "300ms",
      transitionTimingFunction: "cubic-bezier(0, 0, 0.2, 1)",
    });
  });

  test("an inline transition shorthand clears the class longhands", () => {
    expect(computedStyle(TAILWIND_V3, "transition duration-300", {style: {transition: "opacity 1s"}})).toEqual({transition: "opacity 1s"});
  });

  test("starting: keys reach the host props unchanged", () => {
    expect(computedStyle(".a { opacity: 1; transition: opacity 200ms; @starting-style { opacity: 0; transform: translateX(-100%); } }", "a")).toEqual({
      opacity: 1,
      transitionProperty: "opacity",
      transitionDuration: "200ms",
      transitionTimingFunction: "ease",
      transitionDelay: "0s",
      "starting:opacity": 0,
      "starting:transform": "translateX(-100%)",
    });
  });
});
