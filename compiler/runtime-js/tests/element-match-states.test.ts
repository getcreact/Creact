import {describe, expect, test} from "bun:test";

import "../src/reconciler/on-demand/controls.js";
import "../src/reconciler/on-demand/details.js";
import "../src/reconciler/on-demand/dialog.js";
import "../src/reconciler/on-demand/meters.js";
import "../src/reconciler/on-demand/select.js";
import "../src/reconciler/on-demand/tooltips.js";
import {contextMatches} from "../src/reconciler/style/element-match.js";
import type {CrContextCondition} from "../src/reconciler/style/types.js";
import {uaStyleTable} from "../src/reconciler/style/ua-styles.js";
import {el, state} from "./support/match-nodes.js";

describe(":read-write and :read-only", () => {
  test.each([
    ["an input", el("input")],
    ["a textarea", el("textarea")],
    ["a contentEditable div", el("div", {contentEditable: true})],
  ])(":read-write matches %s", (_name, node) => {
    expect(contextMatches(state("read-write"), node)).toBe(true);
  });

  test.each([
    ["a readOnly input", el("input", {readOnly: true})],
    ["a disabled input", el("input", {disabled: true})],
    ["a checkbox", el("input", {type: "checkbox"})],
    ["a div with contentEditable false", el("div", {contentEditable: "false"})],
    ["a plain div", el("div")],
  ])(":read-only matches %s", (_name, node) => {
    expect(contextMatches(state("read-only"), node)).toBe(true);
  });
});

describe(":required and :optional", () => {
  test.each([
    ["required", "a required input", el("input", {required: true}), true],
    ["required", "a required select", el("select", {required: true}), true],
    ["optional", "a plain textarea", el("textarea"), true],
    ["required", "a div with required", el("div", {required: true}), false],
    ["optional", "a plain div", el("div"), false],
  ] as const)(":%s on %s is %p, form fields only", (name, _node, node, expected) => {
    expect(contextMatches(state(name), node)).toBe(expected);
  });
});

describe("validity states", () => {
  const invalid = {...el("input"), validity: "invalid" as const};
  const shown = {...el("input"), validity: "user-invalid" as const};

  test(":invalid matches the invalid marker", () => {
    expect(contextMatches(state("invalid"), invalid)).toBe(true);
  });

  test(":valid skips the invalid marker", () => {
    expect(contextMatches(state("valid"), invalid)).toBe(false);
  });

  test(":user-invalid waits until the invalid state was shown", () => {
    expect(contextMatches(state("user-invalid"), invalid)).toBe(false);
  });

  test("a shown invalid state matches both :invalid and :user-invalid", () => {
    expect(contextMatches(state("invalid"), shown)).toBe(true);
    expect(contextMatches(state("user-invalid"), shown)).toBe(true);
  });

  test("without a validity marker neither :valid nor :invalid matches", () => {
    expect(contextMatches(state("valid"), el("input"))).toBe(false);
    expect(contextMatches(state("invalid"), el("input"))).toBe(false);
  });
});

describe("other prop-driven states", () => {
  test(":indeterminate matches the prop", () => {
    expect(contextMatches(state("indeterminate"), el("input", {indeterminate: true}))).toBe(true);
  });

  test(":indeterminate skips an input without the prop", () => {
    expect(contextMatches(state("indeterminate"), el("input"))).toBe(false);
  });

  test(":open matches an open dialog", () => {
    expect(contextMatches(state("open"), el("dialog", {open: true}))).toBe(true);
  });

  test(":open skips a closed dialog", () => {
    expect(contextMatches(state("open"), el("dialog"))).toBe(false);
  });

  test.each([
    ["any-link", "a link with an href", el("a", {href: "/x"}), true],
    ["link", "an area with an href", el("area", {href: "/x"}), true],
    ["any-link", "a link without an href", el("a"), false],
    ["link", "a div with an href", el("div", {href: "/x"}), false],
  ] as const)(":%s on %s is %p, needing a link tag with an href", (name, _node, node, expected) => {
    expect(contextMatches(state(name), node)).toBe(expected);
  });

  test(":enabled never matches an element that cannot be disabled", () => {
    expect(contextMatches(state("enabled"), el("div"))).toBe(false);
  });

  test(":enabled matches a button", () => {
    expect(contextMatches(state("enabled"), el("button"))).toBe(true);
  });

  test(":disabled matches a disabled button", () => {
    expect(contextMatches(state("disabled"), el("button", {disabled: true}))).toBe(true);
  });
});

describe("the UA rule that hides closed dialogs", () => {
  function hideRule() {
    const rule = uaStyleTable()["&ua:dialog:not([open])"];
    if (!rule) throw new Error("expected the closed dialog rule");

    return rule;
  }

  test("hides with display none", () => {
    expect(hideRule().display).toBe("none");
  });

  test.each([
    ["a closed dialog", el("dialog"), true],
    ["an open dialog", el("dialog", {open: true}), false],
    ["a details element", el("details"), false],
  ])("matching %s is %p", (_name, node, expected) => {
    expect(contextMatches(hideRule()._when as CrContextCondition, node)).toBe(expected);
  });
});
