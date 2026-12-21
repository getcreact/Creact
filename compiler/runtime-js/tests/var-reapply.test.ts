import {beforeEach, describe, expect, test} from "bun:test";
import {createElement} from "react";

import {setCreactVars} from "../src/theme/vars.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {render} from "./support/render.js";
import {setStyleGlobals} from "./support/style-globals.js";

installJsonHostPerTest();

beforeEach(() => {
  setStyleGlobals({
    styles: {
      themed: {backgroundColor: "var(--cr-runtime-surface)"},
      fixed: {color: "#f8fafc"},
    },
    vars: {"cr-runtime-surface": "#101418"},
  });
});

async function mountBox(className: string): Promise<{handle: number; unmount: () => void}> {
  const unmount = await render(createElement("box", {className}));
  const handle = engine.handleFor("box");
  engine.calls.length = 0;

  return {handle, unmount};
}

describe("setCreactVars repaints live nodes", () => {
  test("a var change re-applies props on a mounted node", async () => {
    const {handle, unmount} = await mountBox("themed");

    setCreactVars({"cr-runtime-surface": "#ffffff"});

    expect(engine.lastPropsSentTo(handle).backgroundColor).toBe("#ffffff");
    unmount();
  });

  test("a node whose props do not change is not re-sent", async () => {
    const {handle, unmount} = await mountBox("fixed");

    setCreactVars({"cr-runtime-surface": "#ffffff"});

    expect(engine.propsSentTo(handle)).toEqual([]);
    unmount();
  });
});
