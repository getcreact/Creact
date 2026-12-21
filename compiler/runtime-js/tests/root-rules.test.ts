import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import "../src/reconciler/on-demand/mediaqueries.js";
import {rootContainerStyle} from "../src/reconciler/style/root-rules.js";
import {hostGlobals} from "./support/globals.js";
import {resetStyleGlobals, setStyleGlobals} from "./support/style-globals.js";

function loadTables(styles: unknown, mq: unknown = {}, vars: unknown = {}): void {
  setStyleGlobals({styles, mq, vars});
}

function setColorScheme(colorScheme: "light" | "dark"): void {
  hostGlobals.__cr_viewport = {width: 800, height: 600, colorScheme};
  globalThis.__cr_invalidateViewport?.();
}

beforeEach(() => {
  setColorScheme("light");
});

afterEach(resetStyleGlobals);

describe("rootContainerStyle", () => {
  test("is empty without :root or body rules", () => {
    loadTables({card: {width: 10}});
    expect(rootContainerStyle()).toEqual({});
  });

  test("body overrides :root for the same property", () => {
    loadTables({"&:root": {color: "red", width: 1}, "&body": {color: "blue"}});
    expect(rootContainerStyle()).toEqual({color: "blue", width: 1});
  });

  test("!important on :root beats normal body, !important on body beats both", () => {
    loadTables({
      "&:root": {color: "red", opacity: 0.5, _important: ["color", "opacity"]},
      "&body": {color: "blue", opacity: 1, _important: ["opacity"]},
    });
    expect(rootContainerStyle()).toEqual({color: "red", opacity: 1});
  });

  describe("media tables", () => {
    beforeEach(() => {
      loadTables(
        {"&body": {color: "black"}},
        {
          "(prefers-color-scheme: dark)": {"&body": {color: "white"}},
          "(min-width: 5000px)": {"&body": {width: 5000}},
        },
      );
    });

    test("a non-matching media table is ignored", () => {
      expect(rootContainerStyle()).toEqual({color: "black"});
    });

    test("a matching media table overrides the base table", () => {
      setColorScheme("dark");

      expect(rootContainerStyle()).toEqual({color: "white"});
    });
  });

  test("var() resolves against defined variables", () => {
    loadTables({"&body": {color: "var(--ink)"}}, {}, {ink: "#123456"});

    expect(rootContainerStyle()).toEqual({color: "#123456"});
  });

  test("a var() without a defined variable is dropped", () => {
    loadTables({"&body": {color: "#000000", backgroundColor: "var(--missing)"}});

    expect(rootContainerStyle()).toEqual({color: "#000000"});
  });
});
