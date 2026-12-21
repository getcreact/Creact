import {describe, expect, test} from "bun:test";

import {buildPropsForHost, resolveStyle} from "../src/reconciler/style/element-style.js";
import {installStyleGlobalsPerTest, loadStyleTable, setVars} from "./support/style-globals.js";

installStyleGlobalsPerTest({
  styles: {
    card: {
      backgroundColor: "var(--cr-runtime-surface)",
      color: "var(--cr-runtime-text, #ffffff)",
      borderRadius: 8,
    },
    "card:hover": {backgroundColor: "var(--cr-runtime-surface-hover)"},
    gap: {paddingLeft: "var(--cr-runtime-pad)"},
    plain: {color: "#f8fafc", fontSize: 28},
    missing: {color: "var(--cr-runtime-absent)"},
  },
  vars: {
    "cr-runtime-surface": "#101418",
    "cr-runtime-surface-hover": "#1b2027",
    "cr-runtime-pad": "12px",
  },
});

describe("class table var() substitution", () => {
  test("substitutes a declared variable", () => {
    expect(resolveStyle("card").backgroundColor).toBe("#101418");
  });

  test("uses the fallback when the variable is absent", () => {
    expect(resolveStyle("card").color).toBe("#ffffff");
  });

  test("drops a property whose variable resolves to nothing", () => {
    expect(resolveStyle("missing")).toEqual({});
  });

  test("coerces a substituted length on a numeric prop", () => {
    expect(resolveStyle("gap")).toEqual({paddingLeft: 12});
  });

  test("substitutes inside variant entries", () => {
    expect(resolveStyle("card", {hover: true}).backgroundColor).toBe("#1b2027");
  });

  test("leaves entries without var() untouched", () => {
    expect(resolveStyle("plain")).toEqual({color: "#f8fafc", fontSize: 28});
  });

  test("a changed variable shows in the next resolve", () => {
    expect(resolveStyle("card").backgroundColor).toBe("#101418");

    setVars({"cr-runtime-surface": "#ffffff"});

    expect(resolveStyle("card").backgroundColor).toBe("#ffffff");
  });

  test("buildPropsForHost resolves class vars too", () => {
    expect(buildPropsForHost({className: "card"})).toEqual({backgroundColor: "#101418", color: "#ffffff", borderRadius: 8});
  });

  test("a table without any var() resolves its entries as written", () => {
    loadStyleTable({plain: {color: "#f8fafc"}});

    expect(resolveStyle("plain")).toEqual({color: "#f8fafc"});
  });
});
