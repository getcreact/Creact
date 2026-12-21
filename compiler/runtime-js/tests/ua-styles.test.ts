import {describe, expect, test} from "bun:test";

import "../src/reconciler/on-demand/controls.js";
import "../src/reconciler/on-demand/details.js";
import "../src/reconciler/on-demand/dialog.js";
import "../src/reconciler/on-demand/meters.js";
import "../src/reconciler/on-demand/select.js";
import "../src/reconciler/on-demand/tooltips.js";
import {contextMatches} from "../src/reconciler/style/element-match.js";
import type {CrContextCondition} from "../src/reconciler/style/types.js";
import inputUaRules from "../src/reconciler/style/ua-inputs.js";
import meterUaRules from "../src/reconciler/style/ua-meters.js";
import {selectUaRules} from "../src/reconciler/style/ua-select.js";
import {isUaEntry, uaStyleTable} from "../src/reconciler/style/ua-styles.js";
import {detailsUaRules, dialogUaRules, tooltipUaRules} from "../src/reconciler/style/ua-top-layer.js";
import {el} from "./support/match-nodes.js";

function controlAndTopLayerRules() {
  return [...inputUaRules(), ...selectUaRules(), ...meterUaRules(), ...dialogUaRules(), ...detailsUaRules(), ...tooltipUaRules()];
}

function headingRule() {
  const rule = uaStyleTable()["&ua:h1"];
  if (!rule) throw new Error("expected the h1 rule");

  return rule;
}

describe("the UA stylesheet table with every feature registered", () => {
  test("no two control or top-layer rules share a selector", () => {
    const selectors = controlAndTopLayerRules().map(([selector]) => selector);

    expect(new Set(selectors).size).toBe(selectors.length);
  });

  test("every control and top-layer rule keeps its own table key", () => {
    const table = uaStyleTable();

    for (const [selector, when] of controlAndTopLayerRules()) expect(table[`&ua:${selector}`]?._when).toEqual(when);
  });

  test("the heading rule is a UA entry at the UA rank", () => {
    const h1 = headingRule();

    expect(isUaEntry(h1)).toBe(true);
    expect(h1.fontSize).toBe("200%");
    expect(h1._rank).toBe(-1);
  });

  test("the heading rule matches a classless h1", () => {
    expect(contextMatches(headingRule()._when as CrContextCondition, el("h1"))).toBe(true);
  });

  test("the heading rule skips an h2", () => {
    expect(contextMatches(headingRule()._when as CrContextCondition, el("h2"))).toBe(false);
  });
});
