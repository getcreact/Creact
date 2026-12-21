import {describe, expect, test} from "bun:test";

import {hasConditions, isBareRoot, nestedContext, selectorContext} from "../src/cascade/selector-context";
import {subjectOf} from "../src/cascade/selector-compound";
import type {CrCombinator, CrComplex, CrCompound} from "../src/cascade/types";

function compound(parts: Partial<CrCompound> = {}): CrCompound {
  return {
    classes: [],
    tag: null,
    states: [],
    attrs: [],
    pseudo: [],
    not: [],
    any: [],
    has: [],
    root: false,
    element: null,
    ...parts,
  };
}

function classes(...names: string[]): CrCompound {
  return compound({classes: names});
}

function complex(compounds: CrCompound[], combinators: CrCombinator[] = []): CrComplex {
  return {compounds, combinators, specificity: 0};
}

const ROOT = compound({root: true});

describe("subjectOf", () => {
  test("is the last compound", () => {
    const subject = classes("c");

    expect(subjectOf(complex([classes("a"), subject], ["descendant"]))).toBe(subject);
  });
});

describe("hasConditions", () => {
  test("classes, states and root are not conditions", () => {
    expect(hasConditions(compound({classes: ["a"], states: ["hover"], root: true}))).toBe(false);
  });

  const CONDITIONS: readonly (readonly [string, Partial<CrCompound>])[] = [
    ["a tag", {tag: "div"}],
    ["an attribute", {attrs: [["data-x"]]}],
    ["a structural pseudo-class", {pseudo: ["first-child"]}],
    [":not()", {not: [{self: ["a"]}]}],
    [":is()", {any: [[{self: ["a"]}]]}],
    [":has()", {has: [{rel: "desc", sel: {self: ["a"]}}]}],
    ["a pseudo-element", {element: "placeholder"}],
  ];

  test.each(CONDITIONS)("%s is a condition", (_name, parts) => {
    expect(hasConditions(compound(parts))).toBe(true);
  });
});

describe("isBareRoot", () => {
  test("true for a root compound with nothing else", () => {
    expect(isBareRoot(ROOT)).toBe(true);
  });

  const NOT_BARE: readonly (readonly [string, Partial<CrCompound>])[] = [
    ["a non-root compound", {classes: ["a"]}],
    ["a root with a class", {root: true, classes: ["dark"]}],
    ["a root with a state", {root: true, states: ["hover"]}],
    ["a root with an attribute", {root: true, attrs: [["data-theme"]]}],
  ];

  test.each(NOT_BARE)("false for %s", (_name, parts) => {
    expect(isBareRoot(compound(parts))).toBe(false);
  });
});

describe("selectorContext", () => {
  test("a plain class subject without extra classes is empty", () => {
    expect(selectorContext(complex([classes("c")]), [], [])).toEqual({});
  });

  test("extra subject classes go in self", () => {
    expect(selectorContext(complex([classes("c", "d")]), ["d"], [])).toEqual({self: ["d"]});
  });

  test("one state is written as state", () => {
    expect(selectorContext(complex([classes("c")]), [], ["hover"])).toEqual({is: {state: "hover"}});
  });

  test("several states are written as states", () => {
    expect(selectorContext(complex([classes("c")]), [], ["hover", "focus"])).toEqual({
      is: {states: ["hover", "focus"]},
    });
  });

  test("the subject's conditions go in is", () => {
    const subject = compound({
      classes: ["c"],
      tag: "li",
      attrs: [["data-x", "=", "1"]],
      pseudo: ["first-child"],
      not: [{self: ["off"]}],
      any: [[{self: ["a"]}, {self: ["b"]}]],
      has: [{rel: "child", sel: {self: ["icon"]}}],
      root: true,
    });

    expect(selectorContext(complex([subject]), [], [])).toEqual({
      is: {
        tag: "li",
        attrs: [["data-x", "=", "1"]],
        pseudo: ["first-child"],
        not: [{self: ["off"]}],
        any: [[{self: ["a"]}, {self: ["b"]}]],
        has: [{rel: "child", sel: {self: ["icon"]}}],
        root: true,
      },
    });
  });

  test("steps run from the nearest compound outwards", () => {
    const selector = complex([classes("a"), classes("b"), classes("c")], ["descendant", "child"]);

    expect(selectorContext(selector, [], [])).toEqual({
      up: [{classes: ["b"], child: true}, {classes: ["a"]}],
    });
  });

  test("sibling combinators become rel", () => {
    const selector = complex([classes("a"), classes("b"), classes("c")], ["sibling", "next"]);

    expect(selectorContext(selector, [], [])).toEqual({
      up: [
        {classes: ["b"], rel: "next"},
        {classes: ["a"], rel: "sibling"},
      ],
    });
  });

  test("a step carries its own states and conditions", () => {
    const hovered = compound({classes: ["a"], states: ["hover"], tag: "div"});
    const selector = complex([hovered, classes("c")], ["descendant"]);

    expect(selectorContext(selector, [], [])).toEqual({
      up: [{classes: ["a"], tag: "div", state: "hover"}],
    });
  });

  test("consecutive bare roots collapse into the nearest one", () => {
    const selector = complex([ROOT, ROOT, classes("c")], ["child", "child"]);

    expect(selectorContext(selector, [], [])).toEqual({
      up: [{classes: [], root: true, child: true}],
    });
  });

  test("roots apart from each other or with a condition are kept", () => {
    const themed = compound({root: true, classes: ["dark"]});
    const selector = complex([ROOT, themed, ROOT, classes("a"), ROOT, classes("c")], ["descendant", "descendant", "descendant", "descendant", "descendant"]);

    expect(selectorContext(selector, [], [])).toEqual({
      up: [{classes: [], root: true}, {classes: ["a"]}, {classes: [], root: true}, {classes: ["dark"], root: true}, {classes: [], root: true}],
    });
  });
});

describe("nestedContext", () => {
  test("keeps all of the subject's classes and states", () => {
    const subject = compound({classes: ["c", "d"], states: ["hover"]});
    const selector = complex([classes("a"), subject], ["child"]);

    expect(nestedContext(selector)).toEqual({
      self: ["c", "d"],
      is: {state: "hover"},
      up: [{classes: ["a"], child: true}],
    });
  });
});
