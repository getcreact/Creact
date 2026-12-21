import {describe, expect, test} from "bun:test";

import {keyframesToCss} from "../src/web/css/keyframes.js";
import {formatValue} from "../src/web/css/values.js";

describe("formatValue", () => {
  test.each([
    ["flexGrow", 1, "1"],
    ["opacity", 0.5, "0.5"],
    ["zIndex", 3, "3"],
    ["lineHeight", 1.4, "1.4"],
    ["aspectRatio", 2, "2"],
    ["animationIterationCount", 3, "3"],
    ["columnCount", 2, "2"],
  ])("the unitless %s keeps the raw number %p", (prop, value, css) => {
    expect(formatValue(prop, value)).toBe(css);
  });

  test("a length number gets px", () => {
    expect(formatValue("width", 12)).toBe("12px");
  });
});

describe("keyframesToCss", () => {
  test("rebuilds each stop as a percentage rule in a named @keyframes block", () => {
    const css = keyframesToCss({
      fade: {
        stops: [
          {offset: 0, props: {opacity: 0.25}},
          {offset: 1, props: {opacity: 1, paddingX: 4}},
        ],
      },
    });

    expect(css).toContain("@keyframes fade");
    expect(css).toContain("0% { opacity: 0.25; }");
    expect(css).toContain("padding-left: 4px;");
  });
});
