import {describe, expect, test} from "bun:test";

import featureOfTag from "../src/reconciler/elements/tag-features.js";
import {HTML_TAG_PRIMITIVES} from "../src/reconciler/elements/tags.js";
import {type CrUaRule, uaRule} from "../src/reconciler/style/ua-rule.js";

type CrUaStylesModule = typeof import("../src/reconciler/style/ua-styles.js");

async function freshUaStyles(): Promise<CrUaStylesModule> {
  return (await import(`../src/reconciler/style/ua-styles.js?fresh=${Math.random()}`)) as CrUaStylesModule;
}

function gadgetRules(): readonly CrUaRule[] {
  return [uaRule("cr-gadget", {width: 42})];
}

describe("user-agent rules of optional features", () => {
  test("the base table has the text tags", async () => {
    const {uaStyleTable} = await freshUaStyles();

    expect(uaStyleTable()["&ua:h1"]?.fontSize).toBe("200%");
  });

  test("the base table has no control rules", async () => {
    const {uaStyleTable} = await freshUaStyles();
    const table = uaStyleTable();

    expect(table["&ua:select"]).toBeUndefined();
    expect(table["&ua:dialog"]).toBeUndefined();
  });

  test("a feature adds its rules after the table was read", async () => {
    const {registerUaRules, uaStyleTable} = await freshUaStyles();
    expect(uaStyleTable()["&ua:cr-gadget"]).toBeUndefined();

    registerUaRules(gadgetRules);

    expect(uaStyleTable()["&ua:cr-gadget"]?.width).toBe(42);
  });

  test("a feature's rules are marked as UA entries", async () => {
    const {isUaEntry, registerUaRules, uaStyleTable} = await freshUaStyles();
    registerUaRules(gadgetRules);
    const entry = uaStyleTable()["&ua:cr-gadget"];
    if (!entry) throw new Error("expected the gadget rule");

    expect(isUaEntry(entry)).toBe(true);
  });

  test("registering the same rules twice keeps the built table", async () => {
    const {registerUaRules, uaStyleTable} = await freshUaStyles();
    registerUaRules(gadgetRules);
    const table = uaStyleTable();
    registerUaRules(gadgetRules);

    expect(uaStyleTable()).toBe(table);
  });
});

function styledTags(table: Record<string, unknown>): string[] {
  return Object.keys(table).map((key) => key.slice("&ua:".length).split(":")[0] ?? "");
}

describe("user-agent rules of the base table", () => {
  test("style only tags creact renders", async () => {
    const {uaStyleTable} = await freshUaStyles();

    expect(styledTags(uaStyleTable()).filter((tag) => HTML_TAG_PRIMITIVES[tag] === undefined)).toEqual([]);
  });

  test("tags creact does not render need no style feature", () => {
    expect(["ins", "del", "samp"].map(featureOfTag)).toEqual([undefined, undefined, undefined]);
  });
});
