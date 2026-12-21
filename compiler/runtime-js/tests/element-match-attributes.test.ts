import {describe, expect, test} from "bun:test";

import "../src/reconciler/on-demand/controls.js";
import "../src/reconciler/on-demand/details.js";
import "../src/reconciler/on-demand/dialog.js";
import "../src/reconciler/on-demand/meters.js";
import "../src/reconciler/on-demand/select.js";
import "../src/reconciler/on-demand/tooltips.js";
import {contextMatches} from "../src/reconciler/style/element-match.js";
import {attr, el} from "./support/match-nodes.js";

describe("attribute tests", () => {
  test.each([
    ["for", "htmlFor", attr("for", "=", "name"), el("label", {htmlFor: "name"})],
    ["readonly", "readOnly", attr("readonly"), el("input", {readOnly: true})],
    ["tabindex", "tabIndex", attr("tabindex", "=", "0"), el("div", {tabIndex: 0})],
  ])("the HTML attribute %s reads the React prop %s", (_attribute, _prop, condition, node) => {
    expect(contextMatches(condition, node)).toBe(true);
  });

  test("a true boolean prop is present", () => {
    expect(contextMatches(attr("disabled"), el("button", {disabled: true}))).toBe(true);
  });

  test("a false boolean prop is absent", () => {
    expect(contextMatches(attr("disabled"), el("button", {disabled: false}))).toBe(false);
  });

  test("a false enumerated prop serialises to the string false", () => {
    expect(contextMatches(attr("draggable", "=", "false"), el("div", {draggable: false}))).toBe(true);
  });

  test("a false data prop serialises to the string false", () => {
    expect(contextMatches(attr("data-on", "=", "false"), el("div", {"data-on": false}))).toBe(true);
  });

  test("~= with an empty value never matches", () => {
    expect(contextMatches(attr("data-c", "~=", ""), el("div", {"data-c": ""}))).toBe(false);
  });

  test("~= matches one word of a space-separated list", () => {
    expect(contextMatches(attr("data-c", "~=", "b"), el("div", {"data-c": "a b"}))).toBe(true);
  });
});
