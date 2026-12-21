import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {handlerPropFor} from "../src/reconciler/event-specs.js";
import {SHORTHAND_LONGHANDS} from "../src/reconciler/prop-order.js";
import {buildPropsForHost, resolveStyle} from "../src/reconciler/style/element-style.js";
import {translateProps} from "../src/web/css/translate.js";
import {resetStyleGlobals, setStyleGlobals} from "./support/style-globals.js";

const TAILWIND_TABLE = {
  transition: {
    transitionProperty: "color, background-color",
    transitionTimingFunction: "cubic-bezier(0.4, 0, 0.2, 1)",
    transitionDuration: "150ms",
    _rank: 1,
  },
  "duration-300": {transitionDuration: "300ms", _rank: 2},
  "ease-out": {transitionTimingFunction: "cubic-bezier(0, 0, 0.2, 1)", _rank: 3},
  drawer: {
    transform: "none",
    opacity: 1,
    "starting:transform": "translateX(-100%)",
    "starting:opacity": 0,
    _rank: 4,
  },
};

function loadTables(styles: object): void {
  setStyleGlobals({styles, mq: {}, viewport: {width: 800, height: 600}});
}

afterEach(resetStyleGlobals);

const MERGED_TRANSITION = {
  transitionProperty: "color, background-color",
  transitionDuration: "300ms",
  transitionTimingFunction: "cubic-bezier(0, 0, 0.2, 1)",
};

describe("transition longhands merge across classes", () => {
  beforeEach(() => loadTables(TAILWIND_TABLE));

  test.each(["transition duration-300 ease-out", "ease-out duration-300 transition"])("duration and easing classes override only their own longhand in %s", (className) => {
    expect(resolveStyle(className)).toEqual(MERGED_TRANSITION);
  });

  test("buildPropsForHost sends the merged transition longhands", () => {
    expect(buildPropsForHost({className: "transition duration-300 ease-out"})).toEqual(MERGED_TRANSITION);
  });

  test("an inline transition shorthand clears every class transition longhand", () => {
    expect(buildPropsForHost({className: "transition duration-300", style: {transition: "opacity 1s", color: "red"}})).toEqual({transition: "opacity 1s", color: "red"});
  });
});

describe("animation longhands", () => {
  test("an inline animation shorthand clears every class animation longhand", () => {
    loadTables({spin: {animationName: "spin", animationDuration: "1s", animationPlayState: "paused"}});

    expect(buildPropsForHost({className: "spin", style: {animation: "none"}})).toEqual({animation: "none"});
  });

  test("the transition shorthand lists its four longhands", () => {
    expect(SHORTHAND_LONGHANDS.transition).toHaveLength(4);
  });

  test("the animation shorthand lists its eight longhands", () => {
    expect(SHORTHAND_LONGHANDS.animation).toHaveLength(8);
  });
});

describe("@starting-style keys", () => {
  test("starting: keys pass through the class merge and host props unchanged", () => {
    loadTables(TAILWIND_TABLE);

    expect(buildPropsForHost({className: "drawer transition"})).toMatchObject({
      transform: "none",
      opacity: 1,
      "starting:transform": "translateX(-100%)",
      "starting:opacity": 0,
    });
  });

  test("the web backend still translates the other props next to them", () => {
    expect(translateProps("box", {"starting:opacity": 0, transitionDuration: "300ms"}, "").css["transition-duration"]).toBe("300ms");
  });

  test("the web backend leaves starting: keys out of the inline css", () => {
    expect(translateProps("box", {"starting:opacity": 0, opacity: 1}, "").css).toEqual({opacity: "1"});
  });

  test("the web backend translates a transition longhand on its own", () => {
    expect(translateProps("box", {transitionDuration: "300ms"}, "").css).toEqual({"transition-duration": "300ms"});
  });
});

describe("motion event handler names", () => {
  test.each([
    ["transitionrun", "onTransitionRun"],
    ["transitionstart", "onTransitionStart"],
    ["transitionend", "onTransitionEnd"],
    ["transitioncancel", "onTransitionCancel"],
    ["animationstart", "onAnimationStart"],
    ["animationiteration", "onAnimationIteration"],
    ["animationend", "onAnimationEnd"],
    ["animationcancel", "onAnimationCancel"],
  ])("the DOM motion event %s maps to %s", (type, prop) => {
    expect(handlerPropFor(type)).toBe(prop);
  });

  test.each([
    ["click", "onClick"],
    ["keyDown", "onKeyDown"],
    ["constructor", "onConstructor"],
  ])("the other event type %s keeps the generic rule as %s", (type, prop) => {
    expect(handlerPropFor(type)).toBe(prop);
  });
});
