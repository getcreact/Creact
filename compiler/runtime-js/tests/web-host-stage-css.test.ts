import {describe, expect, test} from "bun:test";

import {DEBUG_PANEL_CSS} from "../src/web/host/debug-panel-css.js";
import {ELEMENT_CSS, NATIVE_LAYOUT_CSS, STAGE_CSS, stageCss} from "../src/web/host/stage-css.js";

const INHERITED_TEXT_PROPS = new Set([
  "color",
  "direction",
  "font",
  "font-family",
  "font-feature-settings",
  "font-kerning",
  "font-size",
  "font-stretch",
  "font-style",
  "font-variant",
  "font-weight",
  "letter-spacing",
  "line-height",
  "tab-size",
  "text-align",
  "text-indent",
  "text-transform",
  "white-space",
  "word-break",
  "word-spacing",
]);

const STAGE_TEXT_PROPS = ["font-family", "font-size", "font-weight", "font-style", "line-height", "letter-spacing", "white-space", "text-align", "text-transform", "color"];

const STAGE_ANCESTORS = ["html", "body", ".cr-page", ".cr-stage-wrap", ".cr-stage-box"];

function selectorMatches(selector: string, base: string): boolean {
  if (selector === base) return true;
  if (!selector.startsWith(base)) return false;

  return /^(\[[^\]]*\]|:[a-z-]+(\([^()]*\))?)+$/.test(selector.slice(base.length));
}

function declarationsFor(css: string, base: string): Map<string, string> {
  const declarations = new Map<string, string>();

  for (const [, selectors, body] of css.matchAll(/([^{}]+)\{([^{}]*)\}/g)) {
    const hit = selectors
      .split(",")
      .map((selector) => selector.trim())
      .some((selector) => selectorMatches(selector, base));
    if (!hit) continue;

    for (const declaration of body.split(";")) {
      const colon = declaration.indexOf(":");
      if (colon < 0) continue;

      declarations.set(declaration.slice(0, colon).trim().toLowerCase(), declaration.slice(colon + 1).trim());
    }
  }

  return declarations;
}

function nodeRule(css: string): string {
  return css.match(/\n\.cr-node \{([^}]*)\}/)?.[1] ?? "";
}

describe("web host stage stylesheet", () => {
  test("the parity reset carries the native renderer defaults", () => {
    expect(STAGE_CSS).toContain("border: 0 solid transparent;");
    expect(STAGE_CSS).toContain(".cr-node::-webkit-scrollbar");
  });

  test("the stage stylesheet carries no debug panel rule", () => {
    expect(STAGE_CSS).not.toContain(".cr-controls");
  });

  test("the debug panel skin carries no rule that reaches inside the stage", () => {
    expect(DEBUG_PANEL_CSS).toContain(".cr-controls");
    expect(DEBUG_PANEL_CSS).not.toContain(".cr-node");
    expect(DEBUG_PANEL_CSS).not.toContain(".cr-stage {");
  });

  test("the stage sets every inherited text property itself", () => {
    const stage = declarationsFor(STAGE_CSS, ".cr-stage");

    expect(STAGE_TEXT_PROPS.filter((prop) => !stage.has(prop))).toEqual([]);
  });

  test("no inherited text property reaches the stage from the debug panel skin", () => {
    const stage = declarationsFor(STAGE_CSS, ".cr-stage");
    const leaks = STAGE_ANCESTORS.flatMap((base) =>
      [...declarationsFor(DEBUG_PANEL_CSS, base).keys()]
        .filter((prop) => INHERITED_TEXT_PROPS.has(prop) && !stage.has(prop))
        .map((prop) => `${base} { ${prop} } inherits into .cr-stage unopposed`),
    );

    expect(leaks).toEqual([]);
  });
});

describe("stageCss by layout mode", () => {
  test("browser layout is the stage and element rules alone", () => {
    expect(stageCss("browser")).toBe(STAGE_CSS + ELEMENT_CSS);
  });

  test("browser layout leaves the browser's own layout initial values alone", () => {
    const css = stageCss("browser");

    expect(css).not.toContain("box-sizing: border-box");
    expect(css).not.toContain("flex-direction: column");
    expect(nodeRule(css)).not.toContain("display:");
    expect(nodeRule(css)).not.toContain("position:");
    expect(nodeRule(css)).not.toContain("min-width:");
  });

  test.each(["box-sizing: border-box;", "flex-direction: column;", "flex-shrink: 0;", "position: relative;", "min-width: 0;", "white-space: pre-wrap;", "flex-wrap: nowrap;"])(
    "the React Native style reset sets %p",
    (declaration) => {
      expect(NATIVE_LAYOUT_CSS).toContain(declaration);
    },
  );

  test("native layout puts the reset between the stage and the element rules", () => {
    const css = stageCss("native");

    expect(css.indexOf(STAGE_CSS)).toBe(0);
    expect(css.indexOf(NATIVE_LAYOUT_CSS)).toBe(STAGE_CSS.length);
    expect(css.indexOf(".cr-text { display: block;")).toBeGreaterThan(css.indexOf("display: flex;"));
  });
});
