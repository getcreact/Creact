import {describe, expect, test} from "bun:test";

import {propsChange} from "../src/reconciler/props-equality.js";

const element = (): object => ({type: "text", props: {}});

const noop = (): void => {};

type CrPropsPair = [string, Record<string, unknown>, Record<string, unknown>];

describe("propsChange", () => {
  test("the same props object is no change", () => {
    const props = {className: "a", tabIndex: 0};

    expect(propsChange(props, props)).toBe("none");
  });

  test.each<CrPropsPair>([
    ["equal primitives", {className: "a"}, {className: "a"}],
    ["equal style values", {style: {width: 1}}, {style: {width: 1}}],
    ["a new element beside equal text", {children: ["a", element()]}, {children: ["a", element()]}],
    ["changed text beside an element, left to React", {children: ["a", element()]}, {children: ["b", element()]}],
    ["an element wrapped in a new array", {children: [element()]}, {children: [[element()]]}],
    ["equal text and number children", {children: ["a", 1]}, {children: ["a", 1]}],
    ["a new ref callback, left to React", {ref: noop}, {ref: () => {}}],
  ])("%s is no change", (_, before, after) => {
    expect(propsChange(before, after)).toBe("none");
  });

  test.each<CrPropsPair>([
    ["a changed prop", {className: "a"}, {className: "b"}],
    ["an added prop", {className: "a"}, {className: "a", id: "x"}],
    ["a removed prop", {className: "a", id: "x"}, {className: "a"}],
    ["a renamed undefined prop", {a: undefined}, {b: undefined}],
    ["a changed style value", {style: {width: 1}}, {style: {width: 2}}],
    ["an added style key", {style: {width: 1}}, {style: {width: 1, height: 1}}],
    ["a removed style", {style: {width: 1}}, {style: undefined}],
    ["a changed collapsed number", {children: [1]}, {children: [2]}],
    ["changed text children", {children: "a"}, {children: "b"}],
    ["an added text child", {children: ["a"]}, {children: ["a", "b"]}],
    ["an element replaced by text", {children: element()}, {children: "a"}],
    ["an added element child", {children: ["a"]}, {children: ["a", element()]}],
    ["a handler change beside a rendered change", {onClick: noop, className: "a"}, {onClick: () => {}, className: "b"}],
    ["an added handler", {}, {onClick: noop}],
    ["a removed handler", {onClick: noop}, {}],
    ["a handler set to undefined", {onClick: noop}, {onClick: undefined}],
    ["a new function in a non-handler prop", {render: noop}, {render: () => {}}],
  ])("%s is rendered", (_, before, after) => {
    expect(propsChange(before, after)).toBe("rendered");
  });

  test("a replaced event handler is a handler change only", () => {
    expect(propsChange({onClick: noop}, {onClick: () => {}})).toBe("handlers");
  });
});

describe("propsChange with normalized props", () => {
  const reactBefore = {children: ["a"]};
  const reactAfter = {children: ["b"]};
  const before = {...reactBefore, __crTag: "div"};

  test("skips what the React props already settled", () => {
    expect(propsChange(before, {...reactAfter, __crTag: "div"}, reactBefore, reactAfter)).toBe("none");
  });

  test("still sees a normalized prop the React props do not have", () => {
    expect(propsChange(before, {...reactAfter, __crTag: "div", display: "none"}, reactBefore, reactAfter)).toBe("rendered");
  });

  test("compares normalized children that are not the React children", () => {
    expect(propsChange(before, {children: ["b"], __crTag: "div"}, reactBefore, reactAfter)).toBe("rendered");
  });
});
