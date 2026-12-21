import {describe, expect, test} from "bun:test";

import {cascadeCompare, cascadeStringify} from "../src/reconciler/prop-order.js";

describe("cascadeStringify", () => {
  test("two props sharing one nested object both survive", () => {
    const shared = {style: {color: "#ff0000"}};
    expect(cascadeStringify({a: shared, b: shared})).toBe('{"a":{"style":{"color":"#ff0000"}},"b":{"style":{"color":"#ff0000"}}}');
  });

  test("the same object reused at three depths survives at each one", () => {
    const shared = {inner: {n: 1}};
    expect(JSON.parse(cascadeStringify({a: shared, b: {c: shared}, d: shared}))).toEqual({a: shared, b: {c: shared}, d: shared});
  });

  test("a real cycle is still cut instead of overflowing the stack", () => {
    const cyc: Record<string, unknown> = {nested: {n: 1}};
    cyc.self = cyc;
    expect(cascadeStringify(cyc)).toBe('{"nested":{"n":1}}');
  });

  test("a cycle one level down is cut without losing its siblings", () => {
    const child: Record<string, unknown> = {nested: {n: 1}};
    const root = {a: child, b: {n: 2}};
    child.up = root;
    expect(JSON.parse(cascadeStringify(root))).toEqual({a: {nested: {n: 1}}, b: {n: 2}});
  });
});

describe("cascadeCompare", () => {
  test.each([
    ["border", "borderColor"],
    ["border", "borderWidth"],
    ["border", "borderTop"],
    ["borderWidth", "borderTop"],
    ["borderWidth", "borderTopWidth"],
    ["background", "backgroundColor"],
    ["overflow", "overflowX"],
    ["inset", "top"],
    ["margin", "marginX"],
    ["marginX", "marginLeft"],
    ["padding", "paddingHorizontal"],
    ["paddingHorizontal", "paddingLeft"],
    ["borderRadius", "borderTopLeftRadius"],
    ["outline", "outlineColor"],
    ["flex", "flexBasis"],
    ["font", "fontSize"],
    ["transition", "transitionDuration"],
  ])("%s sorts before %s from either side", (shorthand, longhand) => {
    expect(cascadeCompare(shorthand, longhand)).toBeLessThan(0);
    expect(cascadeCompare(longhand, shorthand)).toBeGreaterThan(0);
  });

  test("the order does not depend on the order the keys arrive in", () => {
    const keys = ["borderColor", "border", "borderTopColor", "borderWidth"];

    expect([...keys].sort(cascadeCompare)).toEqual(["border", "borderColor", "borderWidth", "borderTopColor"]);
    expect([...keys].reverse().sort(cascadeCompare)).toEqual(["border", "borderColor", "borderWidth", "borderTopColor"]);
  });
});
