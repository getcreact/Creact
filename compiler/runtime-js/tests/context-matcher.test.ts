import {beforeEach, describe, expect, test} from "bun:test";
import {createElement} from "react";

import {ancestorWatchOf, contextFacts, setContextMatcher, watchedClassesChanged} from "../src/reconciler/style/context-matcher.js";
import installContextMatcher from "../src/reconciler/style/install-context-matcher.js";
import {classNameHasVariants} from "../src/reconciler/style/variants.js";
import {registeredDependentCount} from "../src/reconciler/tree-dependents.js";
import {CONTEXT_TABLE, darkCard, installContextMatcherPage, loadTable, mountTree, PLAIN_TABLE} from "./support/context-matcher-page.js";
import {handleById} from "./support/registered-nodes.js";

const page = installContextMatcherPage();

beforeEach(() => {
  setContextMatcher(null);
  installContextMatcher();
});

describe("styles with the selector matcher installed", () => {
  test("a rule that looks at an ancestor applies", async () => {
    loadTable(CONTEXT_TABLE);
    await mountTree(darkCard());

    expect(page.engine.createdProps(handleById("card")).backgroundColor).toBe("#000000");
  });

  test("a rule that looks at an ancestor tracks its element", async () => {
    loadTable(CONTEXT_TABLE);
    await mountTree(darkCard());

    expect(registeredDependentCount()).toBe(1);
  });

  test("a rule that looks at an ancestor reports nothing", async () => {
    loadTable(CONTEXT_TABLE);
    await mountTree(darkCard());

    expect(page.reported).not.toHaveBeenCalled();
  });

  test("a tag gets its default style without a report", async () => {
    loadTable(PLAIN_TABLE);
    await mountTree(createElement("h1", {id: "title"}));

    expect(page.engine.createdProps(handleById("title")).fontWeight).toBe(700);
    expect(page.reported).not.toHaveBeenCalled();
  });

  test("a class's margin shorthand replaces the tag's default margins", async () => {
    loadTable({title: {marginX: 0, marginY: 0, _rank: 1}});
    await mountTree(createElement("h1", {id: "title", className: "title"}));
    const props = page.engine.createdProps(handleById("title"));

    expect(props).toMatchObject({marginX: 0, marginY: 0});
    expect(props).not.toHaveProperty("marginTop");
    expect(props).not.toHaveProperty("marginBottom");
  });
});

describe("a loaded table with the selector matcher installed", () => {
  beforeEach(() => {
    loadTable(CONTEXT_TABLE);
  });

  test("feeds the context facts with the rule targets", () => {
    expect(contextFacts()?.targets.has("card")).toBe(true);
  });

  test("feeds the ancestor watch of the target class", () => {
    expect(ancestorWatchOf("card")?.classes.has("dark")).toBe(true);
  });

  test("reports the watched class that changed", () => {
    expect(watchedClassesChanged("dark", "light")).toEqual(["dark"]);
  });

  test("marks the target class as having variants", () => {
    expect(classNameHasVariants("card")).toBe(true);
  });
});
