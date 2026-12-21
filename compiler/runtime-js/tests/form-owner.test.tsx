/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {formControls} from "../src/reconciler/form-owner.js";
import type {CrInstance} from "../src/reconciler/instance-types.js";
import {nodeById} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

function idOf(node: CrInstance): unknown {
  return node.rawProps.id;
}

describe("formControls", () => {
  test("leaves out a nested control whose form attribute names another form", async () => {
    const root = await mount(
      <>
        <form id="outer">
          <input id="own" name="own" />
          <input id="moved" name="moved" form="other" />
        </form>
        <form id="other" />
      </>,
    );

    const outer = nodeById("outer");
    const other = nodeById("other");

    expect(formControls(outer).map(idOf)).toEqual(["own"]);
    expect(formControls(other).map(idOf)).toEqual(["moved"]);
    act(() => root.unmount());
  });
});
