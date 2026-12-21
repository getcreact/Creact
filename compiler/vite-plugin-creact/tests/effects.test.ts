import {describe, expect, test} from "bun:test";

import {compileDeclarations} from "./support/declaration-diagnostics";
import {stylesOf} from "./support/extract";

describe("filters", () => {
  test("drop-shadow gets px lengths and a hex color", () => {
    expect(compileDeclarations("filter: drop-shadow(0 4px 8px rgba(0,0,0,0.6))").style).toEqual({filter: "drop-shadow(0px 4px 8px #00000099)"});
  });

  test("a zero blur keeps its unit next to hue-rotate", () => {
    expect(compileDeclarations("filter: hue-rotate(90deg) blur(0)").style).toEqual({filter: "hue-rotate(90deg) blur(0px)"});
  });
});

describe("effect drop reasons", () => {
  test.each([
    ["box-shadow: 0 0 1cqw red", "box-shadow: unsupported shadow length [shadow]"],
    ["text-shadow: 0 1cqw red", "text-shadow: unsupported shadow length [shadow]"],
    ["filter: drop-shadow(0 0 2px)", "filter: shadow color: currentColor is not supported [filter]"],
    ["filter: drop-shadow(0 1cqw red)", "filter: unsupported shadow length [filter]"],
    ["backdrop-filter: blur(1cqw)", "backdrop-filter: blur(): unsupported length [filter]"],
    ["filter: perspective(none)", "filter: perspective(none) [filter]"],
    ["translate: perspective(none)", "translate: perspective(none) [unsupported-value]"],
    ["transform: perspective(none) banana(1)", "transform: perspective(none) banana(1) [transform]"],
  ])("%s", (declaration, reason) => {
    expect(compileDeclarations(declaration)).toEqual({style: {}, diagnostics: [`dropped: ${reason}`]});
  });
});

test("effects compose with ordinary class properties and :hover variants", () => {
  const styles = stylesOf(`
    .card { background-color: #1e293b; border-radius: 12px; box-shadow: 0 8px 24px rgba(0,0,0,0.55); }
    .card:hover { transform: scale(1.02); }
  `);

  expect(styles.card).toEqual({backgroundColor: "#1e293b", borderRadius: 12, boxShadow: "0px 8px 24px 0px #0000008c"});
  expect(styles["card:hover"]).toEqual({transform: "scale(1.02, 1.02)"});
});
