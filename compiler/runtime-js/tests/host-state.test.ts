import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {createElementInstance, materialize} from "../src/reconciler/instances.js";
import {installStyleReapply} from "../src/reconciler/reapply.js";
import {invalidateStyleCache, invalidateVarCache} from "../src/reconciler/style/invalidation.js";
import {resolveStyle} from "../src/reconciler/style/element-style.js";
import {setCreactVars} from "../src/theme/vars.js";
import {JsonEngineMock} from "./support/json-engine.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import resetHostState from "../src/testing/host-state.js";

afterEach(() => {
  clearHostGlobals("__cr_engine", "__cr_styles", "__cr_vars", "__cr_force_json");
  resetHostState();
  invalidateVarCache();
});

describe("resetHostState", () => {
  test("drops the cached style table, so a later table swap is seen", () => {
    hostGlobals.__cr_styles = {card: {color: "#ff0000"}};
    invalidateStyleCache();
    expect(resolveStyle("card").color).toBe("#ff0000");

    hostGlobals.__cr_styles = {card: {color: "#0000ff"}};
    resetHostState();

    expect(resolveStyle("card").color).toBe("#0000ff");
  });
});

describe("the vars listener across resetHostState", () => {
  let engine: JsonEngineMock;

  beforeEach(() => {
    engine = new JsonEngineMock();
    hostGlobals.__cr_engine = engine;
    hostGlobals.__cr_force_json = true;
    hostGlobals.__cr_vars = {"cr-surface": "#101418"};
    hostGlobals.__cr_styles = {};
    resetHostState();
    invalidateVarCache();
  });

  function restyledAfterVarChange(surface: string): number {
    materialize(createElementInstance("box", {style: {backgroundColor: "var(--cr-surface)"}}));
    engine.calls.length = 0;
    setCreactVars({"cr-surface": surface});

    return engine.callsOf("setProps").length;
  }

  test("is not installed after a reset", () => {
    expect(restyledAfterVarChange("#ffffff")).toBe(0);
  });

  test("restyles var readers once installed", () => {
    installStyleReapply();

    expect(restyledAfterVarChange("#eeeeee")).toBeGreaterThan(0);
  });

  test("is uninstalled by a reset", () => {
    installStyleReapply();
    resetHostState();

    expect(restyledAfterVarChange("#dddddd")).toBe(0);
  });
});
