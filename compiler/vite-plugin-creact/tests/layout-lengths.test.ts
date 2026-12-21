import {describe, expect, test} from "bun:test";

import {extract, styleOf} from "./support/extract";

function widthOf(value: string): unknown {
  return styleOf(`.x { width: ${value}; }`).width;
}

describe("live layout lengths", () => {
  test.each([
    ["10vi", "10vw"],
    ["10vb", "10vh"],
    ["5lvmin", "5vmin"],
    ["5svmax", "5vmax"],
    ["50dvh", "50vh"],
  ])("%s maps onto the live term %s", (value, expected) => {
    expect(widthOf(value)).toBe(expected);
  });

  test("a zero viewport length is the number 0", () => {
    expect(widthOf("0vh")).toBe(0);
    expect(widthOf("calc(50vh - 50vh)")).toBe(0);
  });

  test("calc() folds per term and prints viewport terms before px", () => {
    expect(widthOf("calc(100vw - 2 * 16px)")).toBe("calc(100vw - 32px)");
    expect(widthOf("calc(10px - 5vw)")).toBe("calc(-5vw + 10px)");
    expect(widthOf("calc(100% - (10px + 5vw))")).toBe("calc(100% - 5vw - 10px)");
  });

  test("min() with one argument is that argument", () => {
    expect(widthOf("min(50vh)")).toBe("50vh");
  });

  test("scaling and adding to an expression wraps it in calc()", () => {
    expect(widthOf("calc(2 * min(5%, 10px))")).toBe("calc(2 * min(5%, 10px))");
    expect(widthOf("calc(min(5%, 10px) - 5px)")).toBe("calc(min(5%, 10px) + -5px)");
    expect(widthOf("calc(100% - min(5%, 10px))")).toBe("calc(100% + calc(-1 * min(5%, 10px)))");
  });
});

describe("transform lengths", () => {
  test("print px, percent and mixed terms", () => {
    expect(styleOf(".x { transform: translate(10px, 5%); }")).toEqual({transform: "translate(10px, 5%)"});
    expect(styleOf(".x { transform: translate(calc(10% + 5px)); }")).toEqual({transform: "translate(calc(10% + 5px), 0px)"});
  });

  test.each([
    ["transform: translate(min(10%, 20px))", "transform: unsupported transform function [transform]"],
    ["transform: perspective(min(10%, 20px))", "transform: perspective(min(10%, 20px)) [transform]"],
    ["translate: clamp(1px, 5%, 9px)", "translate: unrecognized value [unsupported-value]"],
  ])("%s needs min()/max()/clamp() and is dropped", (declaration, reason) => {
    const result = extract(`.x { ${declaration}; }`);

    expect(result.styles.x).toEqual({});
    expect(result.warnings).toHaveLength(1);
    expect(result.warnings[0]).toEndWith(`dropped: ${reason}`);
  });
});
