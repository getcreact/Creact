import {describe, expect, test} from "bun:test";

import {extract, styleOf} from "./support/extract";

describe("var() resolving to non-length values", () => {
  test("an ident color resolves", () => {
    expect(styleOf(":root{--a:white}.x{color:var(--a)}")).toEqual({color: "#ffffff"});
  });

  test("an undefined var uses its fallback", () => {
    expect(styleOf(".x{color:var(--missing, red)}")).toEqual({color: "#ff0000"});
  });

  test("a percentage resolves", () => {
    expect(styleOf(":root{--w:50%}.x{width:var(--w)}")).toEqual({width: "50%"});
  });

  test("a var inside a multi-token shorthand resolves", () => {
    expect(styleOf(":root{--p:4px}.x{padding:var(--p) 8px}")).toEqual({paddingY: 4, paddingX: 8});
  });

  test("padding and margin with a single var resolve", () => {
    expect(styleOf(":root{--p:4px}.x{padding:var(--p)}")).toEqual({paddingY: 4, paddingX: 4});
    expect(styleOf(":root{--p:4px}.x{margin:var(--p)}")).toEqual({marginY: 4, marginX: 4});
  });

  test("background shorthand through a var resolves to its color", () => {
    expect(styleOf(":root{--c:red}.x{background:var(--c)}")).toEqual({backgroundColor: "#ff0000"});
  });

  test("transition through a var resolves", () => {
    expect(styleOf(":root{--t:opacity 200ms ease}.x{transition:var(--t)}")).toEqual({
      transitionProperty: "opacity",
      transitionDuration: "200ms",
      transitionTimingFunction: "ease",
      transitionDelay: "0s",
    });
  });

  test("a color with a var alpha keeps its hsl channels", () => {
    expect(styleOf(":root{--a:0.5}.x{color:hsl(10 50% 50% / var(--a))}")).toEqual({color: "#bf554080"});
  });

  test("a var that cannot resolve drops the declaration with a warning", () => {
    const result = extract(".x{color:var(--missing)}");

    expect(result.styles.x).toEqual({});
    expect(result.warnings).toEqual(["[creact] test.css:1:4  .x { color:var(--missing) }  dropped: color is not supported [unresolved-var]"]);
  });

  test("an unresolved var drops only its own declaration", () => {
    expect(styleOf(".x { color: var(--unknown); background-color: #112233; }")).toEqual({backgroundColor: "#112233"});
  });
});

describe("var() in keyframes", () => {
  test("a var nested in a transform function is expanded", () => {
    const {keyframes} = extract(":root{--x:10px}@keyframes k{from{transform:translateX(var(--x))}to{transform:none}}");

    expect(keyframes.k?.stops[0]?.props.transform).toBe("translateX(10px)");
  });

  test("transforms serialize the same in keyframes and in classes", () => {
    const {styles, keyframes} = extract(".x{transform:translate(1px,2px) scale(2,3)}@keyframes k{to{transform:translate(1px,2px) scale(2,3)}}");

    expect(styles.x).toEqual({transform: "translate(1px, 2px) scale(2, 3)"});
    expect(keyframes.k?.stops[0]?.props.transform).toBe("translate(1px, 2px) scale(2, 3)");
  });
});
