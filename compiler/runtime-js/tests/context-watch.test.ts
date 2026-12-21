import {afterEach, describe, expect, spyOn, test} from "bun:test";

import "../src/reconciler/on-demand/selectors.js";
import * as classList from "../src/reconciler/style/class-list.js";
import {contextFacts} from "../src/reconciler/style/context-facts.js";
import {ancestorWatchOf, clearContextCaches, tagRulesAreStateSensitive, watchedAttrsChanged, watchedClassesChanged} from "../src/reconciler/style/context-watch.js";
import {resetStyleGlobals, loadStyleTable} from "./support/style-globals.js";

afterEach(resetStyleGlobals);

function classSetReadsDuring(run: () => void): number {
  contextFacts();
  const reads = spyOn(classList, "classSetOf");
  run();
  const count = reads.mock.calls.length;
  reads.mockRestore();

  return count;
}

describe("ancestorWatchOf", () => {
  test("is null for an element no rule targets", () => {
    loadStyleTable({a: {_target: "body", _when: {up: [{classes: ["card"]}]}, width: 1}});

    expect(ancestorWatchOf("unrelated")).toBeNull();
  });

  describe("reports the rule shape", () => {
    const loadShapes = () =>
      loadStyleTable({
        a: {_target: "s", _when: {is: {pseudo: ["first-child"]}}, width: 1},
        b: {_target: "h", _when: {is: {has: [{rel: "child", sel: {self: ["x"]}}]}}, width: 1},
        c: {_target: "c", _when: {up: [{classes: ["card"], has: [{rel: "desc", sel: {self: ["x"]}}]}]}, width: 1},
      });

    test("a structural pseudo-class watches structure only", () => {
      loadShapes();

      expect(ancestorWatchOf("s")).toMatchObject({structure: true, has: false, hasInContext: false});
    });

    test("a :has() on the element watches has", () => {
      loadShapes();

      expect(ancestorWatchOf("h")).toMatchObject({has: true});
    });

    test("a :has() on an ancestor watches has in context", () => {
      loadShapes();

      expect(ancestorWatchOf("c")).toMatchObject({hasInContext: true});
    });
  });

  test("names nested in an ancestor's :not() are watched", () => {
    loadStyleTable({
      a: {_target: "body", _when: {up: [{classes: ["card"], not: [{self: ["open"], is: {attrs: [["data-x"]]}}]}]}, width: 1},
    });
    const watch = ancestorWatchOf("body");

    expect([...(watch?.classes ?? [])].sort()).toEqual(["card", "open"]);
    expect([...(watch?.attrs ?? [])]).toEqual(["data-x"]);
  });

  test("a tag-only target is found under the empty class key", () => {
    loadStyleTable({a: {_target: "*", _when: {is: {tag: "x-cell"}, up: [{classes: ["grid"]}]}, width: 1}});

    expect(ancestorWatchOf("", "x-cell")?.classes.has("grid")).toBe(true);
  });

  test("an element the default stylesheet cannot target has no watch", () => {
    loadStyleTable({plain: {width: 1}});

    expect(ancestorWatchOf("plain other", "div")).toBeNull();
  });

  test("an element the default stylesheet cannot target reads no class set", () => {
    loadStyleTable({plain: {width: 1}});

    expect(classSetReadsDuring(() => ancestorWatchOf("plain other", "div"))).toBe(0);
  });

  test("is cached", () => {
    loadStyleTable({a: {_target: "body", _when: {up: [{classes: ["card"]}]}, width: 1}});

    expect(ancestorWatchOf("body")).toBe(ancestorWatchOf("body"));
  });

  test("is rebuilt after the caches are cleared", () => {
    loadStyleTable({a: {_target: "body", _when: {up: [{classes: ["card"]}]}, width: 1}});
    const first = ancestorWatchOf("body");

    clearContextCaches();

    expect(ancestorWatchOf("body")).not.toBe(first);
  });
});

describe("tagRulesAreStateSensitive", () => {
  test("true for a tag rule with a state target", () => {
    loadStyleTable({a: {_target: "*:hover", _when: {is: {tag: "x-a"}}, width: 1}});

    expect(tagRulesAreStateSensitive("x-a")).toBe(true);
  });

  test("true for a tag rule with a state test", () => {
    loadStyleTable({b: {_target: "*", _when: {is: {tag: "x-b", states: ["focus"]}}, width: 1}});

    expect(tagRulesAreStateSensitive("x-b")).toBe(true);
  });

  test("false when only an ancestor step has a state", () => {
    loadStyleTable({a: {_target: "*", _when: {is: {tag: "x-a"}, up: [{classes: [], state: "hover"}]}}});

    expect(tagRulesAreStateSensitive("x-a")).toBe(false);
  });

  test("false when no rule targets the tag", () => {
    loadStyleTable({a: {_target: "*", _when: {is: {tag: "x-a"}, up: [{classes: [], state: "hover"}]}}});

    expect(tagRulesAreStateSensitive("x-none")).toBe(false);
  });

  test("true for every tag when an unanchored rule is state sensitive", () => {
    loadStyleTable({a: {_target: "*", _when: {is: {state: "hover", attrs: [["data-x"]]}}, width: 1}});

    expect(tagRulesAreStateSensitive("x-anything")).toBe(true);
  });

  test("recomputed after a table change", () => {
    loadStyleTable({plain: {width: 1}});
    expect(tagRulesAreStateSensitive("x-a")).toBe(false);

    loadStyleTable({a: {_target: "*:hover", _when: {is: {tag: "x-a"}}, width: 1}});

    expect(tagRulesAreStateSensitive("x-a")).toBe(true);
  });
});

describe("watchedAttrsChanged", () => {
  const watchXAndY = () => loadStyleTable({a: {_target: "body", _when: {up: [{classes: [], attrs: [["data-x"], ["data-y"]]}]}}});

  test("empty when no rule watches attributes", () => {
    loadStyleTable({plain: {width: 1}});

    expect(watchedAttrsChanged({"data-x": "1"}, {"data-x": "2"})).toEqual([]);
  });

  test("names a watched attribute whose value changed, ignoring unwatched ones", () => {
    watchXAndY();

    expect(watchedAttrsChanged({"data-x": "1", other: 1}, {"data-x": "2", other: 2})).toEqual(["data-x"]);
  });

  test("names a watched attribute that was added", () => {
    watchXAndY();

    expect(watchedAttrsChanged({}, {"data-y": "on"})).toEqual(["data-y"]);
  });

  test("names a watched attribute that was removed", () => {
    watchXAndY();

    expect(watchedAttrsChanged({"data-y": "on"}, {})).toEqual(["data-y"]);
  });

  test("the same props object has no changes", () => {
    watchXAndY();
    const props = {"data-x": "1"};

    expect(watchedAttrsChanged(props, props)).toEqual([]);
  });
});

describe("watchedClassesChanged", () => {
  const watchOpenAndDark = () => loadStyleTable({a: {_target: "body", _when: {up: [{classes: ["open"]}, {classes: ["dark"]}]}}});

  test("is empty when no rule watches ancestor classes", () => {
    loadStyleTable({plain: {width: 1}});

    expect(watchedClassesChanged("a", "a b")).toEqual([]);
  });

  test("reads no class set when no rule watches ancestor classes", () => {
    loadStyleTable({plain: {width: 1}});

    expect(classSetReadsDuring(() => watchedClassesChanged("a", "a b"))).toBe(0);
  });

  test("names an added watched class, ignoring unwatched ones", () => {
    watchOpenAndDark();

    expect(watchedClassesChanged("card", "card open other")).toEqual(["open"]);
  });

  test("names a removed watched class", () => {
    watchOpenAndDark();

    expect(watchedClassesChanged("card dark", "card")).toEqual(["dark"]);
  });

  test("is empty when the watched classes are unchanged", () => {
    watchOpenAndDark();

    expect(watchedClassesChanged("open", "open")).toEqual([]);
  });
});
