import {describe, expect, test} from "bun:test";

import {serializeGradient} from "../src/values/gradient";
import {compileCss, compileDeclarations} from "./support/declaration-diagnostics";
import {TEST_OPTIONS} from "./support/options";

function backgroundImage(value: string): unknown {
  return compileDeclarations(`background-image: ${value}`).style.backgroundImage;
}

function redStops(count: number): string {
  return Array.from({length: count}, () => "#f00").join(", ");
}

describe("linear gradients", () => {
  test("keep an angle and hex stops", () => {
    expect(backgroundImage("linear-gradient(135deg, #3b82f6 0%, #8b5cf6 100%)")).toBe("linear-gradient(135deg, #3b82f6 0%, #8b5cf6 100%)");
  });

  test("normalize rgb() and hsl() stops to hex", () => {
    expect(backgroundImage("linear-gradient(90deg, rgb(255,0,0), hsl(240 100% 50%))")).toBe("linear-gradient(90deg, #ff0000, #0000ff)");
  });

  test("keep alpha as an 8-digit hex", () => {
    expect(backgroundImage("linear-gradient(0deg, rgba(0,0,0,0.5), #fff)")).toBe("linear-gradient(0deg, #00000080, #ffffff)");
  });

  test.each([
    ["to right", "linear-gradient(to right, #ff0000, #0000ff)"],
    ["to bottom right", "linear-gradient(to bottom right, #ff0000, #0000ff)"],
  ])("keep the %s direction", (direction, expected) => {
    expect(backgroundImage(`linear-gradient(${direction}, #f00, #00f)`)).toBe(expected);
  });

  test("convert turn angles to degrees", () => {
    expect(backgroundImage("linear-gradient(0.25turn, #f00, #00f)")).toBe("linear-gradient(90deg, #ff0000, #0000ff)");
  });

  test("convert stop offsets to px", () => {
    expect(backgroundImage("linear-gradient(90deg, #f00 10px, #00f 5rem)")).toBe("linear-gradient(90deg, #ff0000 10px, #0000ff 80px)");
  });

  test("keep 32 stops", () => {
    expect(backgroundImage(`linear-gradient(90deg, ${redStops(32)})`)).toBe(`linear-gradient(90deg, ${Array(32).fill("#ff0000").join(", ")})`);
  });
});

describe("radial gradients", () => {
  test("default to an ellipse at the center", () => {
    expect(backgroundImage("radial-gradient(#f00, #00f)")).toBe("radial-gradient(ellipse at center center, #ff0000, #0000ff)");
  });

  test("spell a keyword position on both axes", () => {
    expect(backgroundImage("radial-gradient(ellipse at center, #f00, #00f)")).toBe("radial-gradient(ellipse at center center, #ff0000, #0000ff)");
  });

  test("keep the shape and a percentage position", () => {
    expect(backgroundImage("radial-gradient(circle at 30% 70%, #f00, #00f)")).toBe("radial-gradient(circle at 30% 70%, #ff0000, #0000ff)");
  });

  test.each([
    ["farthest-corner", "radial-gradient(circle at center center, #ff0000, #0000ff)"],
    ["closest-side", "radial-gradient(circle closest-side at center center, #ff0000, #0000ff)"],
  ])("leave out only the default extent, here %s", (extent, expected) => {
    expect(backgroundImage(`radial-gradient(circle ${extent}, #f00, #00f)`)).toBe(expected);
  });

  test("print radii in px and percent", () => {
    expect(backgroundImage("radial-gradient(1rem 20%, #f00, #00f)")).toBe("radial-gradient(ellipse 16px 20% at center center, #ff0000, #0000ff)");
  });
});

describe("gradients the runtime cannot draw", () => {
  test.each([
    ["radial-gradient(ellipse calc(10px + 5%) 20px, #f00, #00f)", "radial size: calc() lengths are not supported"],
    ['image-set("a.png" 1x, "b.png" 2x)', "image-set images are not supported"],
    ["linear-gradient(#f00)", "a gradient needs at least two color stops"],
  ])("%s is dropped with its reason", (value, reason) => {
    expect(compileDeclarations(`background-image: ${value}`)).toEqual({
      style: {},
      diagnostics: [`dropped: background-image: ${reason} [gradient]`],
    });
  });

  test("a background shorthand with an unsupported gradient keeps its color", () => {
    expect(compileCss(".x { background: linear-gradient(currentColor, red) #fff; }")).toEqual({
      style: {backgroundColor: "#ffffff"},
      diagnostics: ["dropped: background: color stop: currentColor is not supported [gradient]"],
    });
  });

  test("a conic stop position that is a length is refused", () => {
    const red = {type: "rgb", r: 255, g: 0, b: 0, alpha: 1};
    const conic = {
      type: "gradient",
      value: {
        type: "conic",
        position: {x: {type: "center"}, y: {type: "center"}},
        items: [
          {type: "color-stop", color: red, position: {type: "dimension", value: {unit: "px", value: 10}}},
          {type: "color-stop", color: red},
        ],
      },
    };

    expect(serializeGradient(conic, {...TEST_OPTIONS, emFontSizePx: 16})).toEqual({
      ok: false,
      reason: "conic color stop positions must be angles or percentages",
    });
  });
});
