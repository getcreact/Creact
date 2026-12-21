import {beforeEach, describe, expect, test} from "bun:test";
import {createElement} from "react";

import {
  ancestorWatchOf,
  contextFacts,
  isStateWatched,
  setContextMatcher,
  tagRulesAreStateSensitive,
  watchedAttrsChanged,
  watchedClassesChanged,
} from "../src/reconciler/style/context-matcher.js";
import {contextMatchCount} from "../src/reconciler/style/context-match.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {classNameHasVariants} from "../src/reconciler/style/variants.js";
import {registeredDependentCount} from "../src/reconciler/tree-dependents.js";
import {CONTEXT_TABLE, darkCard, installContextMatcherPage, loadTable, mountTree, PLAIN_TABLE, rerenderTree} from "./support/context-matcher-page.js";
import {handleById} from "./support/registered-nodes.js";

const page = installContextMatcherPage();

beforeEach(() => {
  setContextMatcher(null);
});

describe("styles without the selector matcher", () => {
  test("plain class rules apply", async () => {
    loadTable(PLAIN_TABLE);
    await mountTree(darkCard());

    expect(page.engine.createdProps(handleById("card")).backgroundColor).toBe("#ffffff");
  });

  test("plain class rules report nothing", async () => {
    loadTable(PLAIN_TABLE);
    await mountTree(darkCard());

    expect(page.reported).not.toHaveBeenCalled();
  });

  test("a commit runs no context match", async () => {
    loadTable(PLAIN_TABLE);
    const matchesBefore = contextMatchCount();
    await mountTree(darkCard());

    expect(contextMatchCount()).toBe(matchesBefore);
  });

  test("a commit tracks no element", async () => {
    loadTable(PLAIN_TABLE);
    await mountTree(darkCard());

    expect(registeredDependentCount()).toBe(0);
  });

  test("a class with only a plain :hover rule still has variants", () => {
    loadTable(PLAIN_TABLE);

    expect(classNameHasVariants("card")).toBe(true);
  });

  test("a rule that needs the matcher does not apply", async () => {
    loadTable(CONTEXT_TABLE);
    await mountTree(darkCard());

    expect(page.engine.createdProps(handleById("card")).backgroundColor).toBe("#ffffff");
  });

  test("a rule that needs the matcher is reported once across restyles", async () => {
    loadTable(CONTEXT_TABLE);
    await mountTree(darkCard());
    invalidateStyleCache();
    await rerenderTree(darkCard());

    expect(page.reported).toHaveBeenCalledTimes(1);
    expect(String(page.reported.mock.calls[0]?.[0])).toContain('needs the "selectors" feature');
  });

  test("tags without a default style are not reported", async () => {
    loadTable(PLAIN_TABLE);
    await mountTree(createElement("div", null, createElement("p"), createElement("span")));

    expect(page.reported).not.toHaveBeenCalled();
  });
});

describe("tree questions without the selector matcher", () => {
  beforeEach(() => {
    loadTable(CONTEXT_TABLE);
  });

  test("there are no context facts", () => {
    expect(contextFacts()).toBeNull();
  });

  test("no class has an ancestor watch", () => {
    expect(ancestorWatchOf("card", "h1")).toBeNull();
  });

  test("no class has a watched state", () => {
    expect(isStateWatched("dark")).toBe(false);
  });

  test("no tag rule is state sensitive", () => {
    expect(tagRulesAreStateSensitive("a")).toBe(false);
  });

  test("no class change is watched", () => {
    expect(watchedClassesChanged("dark", "light")).toEqual([]);
  });

  test("no attribute change is watched", () => {
    expect(watchedAttrsChanged({"data-on": true}, {})).toEqual([]);
  });
});
