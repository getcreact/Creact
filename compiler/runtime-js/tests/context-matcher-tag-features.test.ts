import {describe, expect, test} from "bun:test";
import {createElement} from "react";

import featureOfTag from "../src/reconciler/elements/tag-features.js";
import {HTML_TAG_PRIMITIVES} from "../src/reconciler/elements/tags.js";
import type {CrContextCondition} from "../src/reconciler/style/types.js";
import {uaStyleTable} from "../src/reconciler/style/ua-styles.js";
import {installContextMatcherPage, loadTable, mountTree, PLAIN_TABLE, scanNoFeatures} from "./support/context-matcher-page.js";

const page = installContextMatcherPage();

const SELECT_ROW_TAGS: ReadonlySet<string> = new Set(["option", "optgroup"]);

function tagsWithDefaultStyle(): string[] {
  const tags = Object.values(uaStyleTable())
    .map((entry) => (entry._when as CrContextCondition).is?.tag)
    .filter((tag): tag is string => tag !== undefined && HTML_TAG_PRIMITIVES[tag] !== undefined)
    .filter((tag) => !SELECT_ROW_TAGS.has(tag));

  return [...new Set(tags)];
}

describe("tags with a default style", () => {
  test("ask for the selectors feature, so a source that never names them is told", async () => {
    scanNoFeatures();
    loadTable(PLAIN_TABLE);
    await mountTree(createElement("div", null, createElement("h1", {id: "title"}), createElement("strong")));

    expect(page.reported).toHaveBeenCalledTimes(1);
    expect(String(page.reported.mock.calls[0]?.[0])).toContain('<h1> needs the "selectors" feature');
  });

  test("cover a large part of the default style sheet", () => {
    expect(tagsWithDefaultStyle().length).toBeGreaterThan(20);
  });

  test.each(tagsWithDefaultStyle())("<%s> names the feature that styles it", (tag) => {
    expect(featureOfTag(tag)).toEqual(expect.any(String));
  });

  test.each(["div", "p", "span"])("<%s> only lays out and names no feature", (tag) => {
    expect(featureOfTag(tag)).toBeUndefined();
  });
});
