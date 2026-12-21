import {describe, expect, test} from "bun:test";

import {buildPropsForHost, resolveStyle} from "../src/reconciler/style/element-style.js";
import {installStyleGlobalsPerTest, loadStyleTable, setVars} from "./support/style-globals.js";

installStyleGlobalsPerTest({
  styles: {
    card: {backgroundColor: "var(--cr-cache-surface)", borderRadius: 8},
    "card:hover": {backgroundColor: "var(--cr-cache-surface-hover)"},
    "card:focus": {borderColor: "#5b8cff"},
    "card:active": {opacity: 0.5},
    plain: {color: "#f8fafc", fontSize: 28},
    extra: {borderWidth: 2},
  },
  vars: {"cr-cache-surface": "#101418", "cr-cache-surface-hover": "#1b2027"},
});

const LIGHT_VARS = {"cr-cache-surface": "#ffffff", "cr-cache-surface-hover": "#eeeeee"};

describe("resolveStyle cache invalidation", () => {
  test("a vars change invalidates a warm cache entry", () => {
    resolveStyle("card");
    resolveStyle("card");

    setVars(LIGHT_VARS);

    expect(resolveStyle("card").backgroundColor).toBe("#ffffff");
  });

  test("a vars change reaches buildPropsForHost after a warm resolve", () => {
    resolveStyle("card");

    setVars(LIGHT_VARS);

    expect(buildPropsForHost({className: "card"}).backgroundColor).toBe("#ffffff");
  });

  test("a vars change invalidates warm variant entries too", () => {
    expect(resolveStyle("card", {hover: true}).backgroundColor).toBe("#1b2027");

    setVars(LIGHT_VARS);

    expect(resolveStyle("card", {hover: true}).backgroundColor).toBe("#eeeeee");
  });

  test("a style table swap invalidates the cache", () => {
    expect(resolveStyle("plain")).toEqual({color: "#f8fafc", fontSize: 28});

    loadStyleTable({plain: {color: "#000000"}});

    expect(resolveStyle("plain")).toEqual({color: "#000000"});
  });
});

describe("resolveStyle cache keys", () => {
  test("a hover resolve does not change the cached base entry", () => {
    resolveStyle("card");
    resolveStyle("card", {hover: true});

    expect(resolveStyle("card").backgroundColor).toBe("#101418");
  });

  test("a base resolve does not change the cached hover entry", () => {
    resolveStyle("card", {hover: true});
    resolveStyle("card");

    expect(resolveStyle("card", "hover").backgroundColor).toBe("#1b2027");
  });

  test("focus and active entries keep only their own variant", () => {
    expect(resolveStyle("card", {focus: true})).toMatchObject({borderColor: "#5b8cff"});
    expect(resolveStyle("card", {focus: true}).opacity).toBeUndefined();
    expect(resolveStyle("card", {active: true})).toMatchObject({opacity: 0.5});
    expect(resolveStyle("card", {active: true}).borderColor).toBeUndefined();
  });

  test("combined states get their own entry with both variants", () => {
    resolveStyle("card", {focus: true});
    resolveStyle("card", {active: true});

    expect(resolveStyle("card", {focus: true, active: true})).toMatchObject({borderColor: "#5b8cff", opacity: 0.5});
  });

  test("class count is part of the key", () => {
    expect(resolveStyle("plain").borderWidth).toBeUndefined();
    expect(resolveStyle("plain extra").borderWidth).toBe(2);
    expect(resolveStyle("plain").borderWidth).toBeUndefined();
  });

  test("an array of classes resolves like its joined string", () => {
    resolveStyle("plain extra");

    expect(resolveStyle(["plain", "extra"]).borderWidth).toBe(2);
  });
});

describe("resolveStyle result isolation", () => {
  test("mutating a returned object does not poison later resolves", () => {
    const first = resolveStyle("plain");
    first.color = "#ff0000";
    delete first.fontSize;

    expect(resolveStyle("plain")).toEqual({color: "#f8fafc", fontSize: 28});
  });

  test("two resolves of the same class return distinct objects", () => {
    expect(resolveStyle("plain")).not.toBe(resolveStyle("plain"));
  });

  test("buildPropsForHost returns a fresh object per call", () => {
    expect(buildPropsForHost({className: "plain"})).not.toBe(buildPropsForHost({className: "plain"}));
  });

  test("mutating buildPropsForHost output does not poison later calls", () => {
    const props = buildPropsForHost({className: "plain"});
    props.color = "#ff0000";
    props.text = "hi";

    expect(buildPropsForHost({className: "plain"})).toEqual({color: "#f8fafc", fontSize: 28});
    expect(resolveStyle("plain")).toEqual({color: "#f8fafc", fontSize: 28});
  });

  test("inline style overrides do not leak into the class cache", () => {
    expect(buildPropsForHost({className: "plain", style: {color: "#00ff00"}}).color).toBe("#00ff00");
    expect(buildPropsForHost({className: "plain"}).color).toBe("#f8fafc");
    expect(resolveStyle("plain").color).toBe("#f8fafc");
  });
});
