import {afterEach, describe, expect, test} from "bun:test";

import "../src/reconciler/on-demand/selectors.js";
import {contextFacts, contextRulesMayTarget, type CrContextFacts} from "../src/reconciler/style/context-facts.js";
import {TAG_PROP} from "../src/reconciler/style/element-tag.js";
import type {CrStyleTable} from "../src/reconciler/style/types.js";
import {resetStyleGlobals, loadStyleTable} from "./support/style-globals.js";

afterEach(resetStyleGlobals);

function factsOf(table: CrStyleTable): CrContextFacts {
  loadStyleTable(table);
  const facts = contextFacts();
  if (!facts) throw new Error("expected context facts");

  return facts;
}

const tagged = (tag: string): Record<string, unknown> => ({[TAG_PROP]: tag});

describe("contextFacts", () => {
  test("the default stylesheet alone anchors on tags only", () => {
    const facts = factsOf({plain: {width: 1}});

    expect(facts.tags.has("h1")).toBe(true);
    expect(facts.targets.size).toBe(0);
  });

  test("a class-targeted rule adds its class to the targets", () => {
    expect(factsOf({a: {_target: "body", _when: {up: [{classes: ["card"]}]}, width: 1}}).targets.has("body")).toBe(true);
  });

  test("a tag-anchored rule adds its tag", () => {
    expect(factsOf({b: {_target: "*", _when: {is: {tag: "x-panel"}, up: [{classes: ["card"]}]}, width: 1}}).tags.has("x-panel")).toBe(true);
  });

  test("an unanchored rule sets anyRules", () => {
    expect(factsOf({c: {_target: "*", _when: {up: [{classes: ["card"]}]}, width: 1}}).anyRules).toBe(true);
  });

  describe("watched ancestor names", () => {
    const facts = () =>
      factsOf({
        a: {_target: "body", _when: {up: [{classes: ["card"], attrs: [["data-open"]]}]}, width: 1},
        b: {
          _target: "body",
          _when: {
            up: [
              {
                classes: ["list"],
                not: [{self: ["closed"], is: {attrs: [["data-x"]]}}],
                any: [[{up: [{classes: ["outer"], attrs: [["data-y"]]}]}]],
              },
            ],
          },
          width: 1,
        },
      });

    test.each(["card", "list", "closed", "outer"])("the ancestor class %s is watched, nested ones included", (name) => {
      expect(facts().ancestorClasses.has(name)).toBe(true);
    });

    test.each(["data-open", "data-x", "data-y"])("the ancestor attribute %s is watched, nested ones included", (name) => {
      expect(facts().ancestorAttrs.has(name)).toBe(true);
    });
  });

  test("a dynamic state on an ancestor step counts as state watching", () => {
    const facts = factsOf({b: {_target: "body", _when: {up: [{classes: ["row"], state: "hover"}]}, width: 1}});

    expect(facts.stateClasses.has("row")).toBe(true);
    expect(facts.anyStateAncestor).toBe(false);
  });

  test("a static state on an ancestor step does not count as state watching", () => {
    const facts = factsOf({a: {_target: "body", _when: {up: [{classes: ["box"], state: "checked"}]}, width: 1}});

    expect(facts.stateClasses.has("box")).toBe(false);
  });

  test("a dynamic state on a classless ancestor step watches any ancestor", () => {
    expect(factsOf({a: {_target: "body", _when: {up: [{classes: [], state: "hover"}]}, width: 1}}).anyStateAncestor).toBe(true);
  });

  test.each([
    ["a sibling combinator", {a: {_target: "b", _when: {up: [{classes: ["a"], rel: "next"}]}, width: 1}}],
    ["a sibling :has()", {a: {_target: "b", _when: {is: {has: [{rel: "next", sel: {self: ["c"]}}]}}, width: 1}}],
    ["an :nth-child(of)", {a: {_target: "r", _when: {is: {pseudo: [{nth: "child", a: 0, b: 2, of: [{self: ["on"]}]}]}}}}],
  ])("%s makes siblings matter", (_name, table) => {
    expect(factsOf(table as CrStyleTable).siblings).toBe(true);
  });

  test.each([
    ["plain rules", {plain: {width: 1}}],
    ["a plain :nth-child()", {a: {_target: "r", _when: {is: {pseudo: [{nth: "child", a: 0, b: 2}]}}}}],
  ])("%s leave siblings out", (_name, table) => {
    expect(factsOf(table as CrStyleTable).siblings).toBe(false);
  });

  test(":focus-within inside :not() still sets focusWithin", () => {
    expect(factsOf({a: {_target: "b", _when: {is: {not: [{is: {state: "focus-within"}}]}}, width: 1}}).focusWithin).toBe(true);
  });
});

describe("contextRulesMayTarget", () => {
  test("follows a class target", () => {
    loadStyleTable({a: {_target: "body", _when: {up: [{classes: ["card"]}]}, width: 1}});

    expect(contextRulesMayTarget("x body", {})).toBe(true);
  });

  test("follows a tag anchor", () => {
    loadStyleTable({b: {_target: "*", _when: {is: {tag: "x-panel"}, up: [{classes: ["card"]}]}, width: 1}});

    expect(contextRulesMayTarget("", tagged("x-panel"))).toBe(true);
  });

  test("skips an element anchored rules cannot target", () => {
    loadStyleTable({
      a: {_target: "body", _when: {up: [{classes: ["card"]}]}, width: 1},
      b: {_target: "*", _when: {is: {tag: "x-panel"}, up: [{classes: ["card"]}]}, width: 1},
    });

    expect(contextRulesMayTarget("other", tagged("div"))).toBe(false);
  });

  test("an unanchored rule may target every element", () => {
    loadStyleTable({c: {_target: "*", _when: {up: [{classes: ["card"]}]}, width: 1}});

    expect(contextRulesMayTarget("other", tagged("div"))).toBe(true);
  });

  test("an attribute-anchored rule does not count as unanchored", () => {
    loadStyleTable({a: {_target: "*", _when: {is: {attrs: [["data-state", "=", "open"]]}}, width: 1}});

    expect(contextFacts()?.anyRules).toBe(false);
  });

  test("an attribute-anchored rule skips elements without the attribute", () => {
    loadStyleTable({a: {_target: "*", _when: {is: {attrs: [["data-state", "=", "open"]]}}, width: 1}});

    expect(contextRulesMayTarget("other", tagged("div"))).toBe(false);
  });

  test("an attribute-anchored rule may target elements carrying the attribute", () => {
    loadStyleTable({a: {_target: "*", _when: {is: {attrs: [["data-state", "=", "open"]]}}, width: 1}});

    expect(contextRulesMayTarget("other", {"data-state": "closed"})).toBe(true);
  });

  test("without author context rules a plain element is not targeted", () => {
    loadStyleTable({plain: {width: 1}});

    expect(contextRulesMayTarget("plain", tagged("div"))).toBe(false);
  });

  test("without author context rules a tag the default stylesheet styles is targeted", () => {
    loadStyleTable({plain: {width: 1}});

    expect(contextRulesMayTarget("", tagged("h1"))).toBe(true);
  });
});
