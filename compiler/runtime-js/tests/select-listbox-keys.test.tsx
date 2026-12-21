/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import type {CrRoot} from "../src/reconciler/root.js";
import {hostProps, key, nodeById} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {CTRL, type CrPicked, Fruits, option, SHIFT, valuesOf} from "./support/listbox.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

beforeEach(() => {
  hostGlobals.__cr_native = {setFocus: () => {}, getNodeRect: () => null};
});

type CrKeyPress = readonly [string, Record<string, unknown>?];

let picks: string[][];
let root: CrRoot;

async function picksAfterKeys(presses: readonly CrKeyPress[]): Promise<string[][]> {
  picks = [];
  root = await mount(<Fruits onPick={(values) => picks.push(values)} />);
  const select = nodeById("sel");
  for (const [keyName, modifiers] of presses) key(select, keyName, modifiers);

  return picks;
}

describe("<select multiple> keyboard", () => {
  test("ArrowDown picks the next enabled row", async () => {
    expect(await picksAfterKeys([["ArrowDown"]])).toEqual([["d"]]);
    act(() => root.unmount());
  });

  test("Shift+ArrowDown extends the selection", async () => {
    expect(await picksAfterKeys([["ArrowDown"], ["ArrowDown", SHIFT]])).toEqual([["d"], ["d", "e"]]);
    act(() => root.unmount());
  });

  test("Ctrl+arrows move the active row without picking", async () => {
    expect(
      await picksAfterKeys([
        ["ArrowUp", CTRL],
        ["ArrowUp", CTRL],
      ]),
    ).toEqual([]);
    expect(hostProps((await option(0)).hostHandle)["data-active"]).toBe("true");
    act(() => root.unmount());
  });

  test("Ctrl+Space toggles the active row", async () => {
    expect(await picksAfterKeys([["ArrowDown"], ["ArrowDown", SHIFT], ["ArrowUp", CTRL], ["ArrowUp", CTRL], [" ", CTRL]])).toEqual([["d"], ["d", "e"], ["b", "d", "e"]]);
    expect(hostProps((await option(1)).hostHandle)["data-active"]).toBe("true");
    act(() => root.unmount());
  });

  test("End picks the last enabled row", async () => {
    expect(await picksAfterKeys([["End"]])).toEqual([["e"]]);
    act(() => root.unmount());
  });

  test("Shift+Home extends the selection to the first enabled row", async () => {
    expect(await picksAfterKeys([["End"], ["Home", SHIFT]])).toEqual([["e"], ["a", "b", "d", "e"]]);
    act(() => root.unmount());
  });

  test("Ctrl+A picks every enabled row", async () => {
    expect(await picksAfterKeys([["a", CTRL]])).toEqual([["a", "b", "d", "e"]]);
    act(() => root.unmount());
  });

  test("typing a label's first letter picks that row", async () => {
    expect(await picksAfterKeys([["e"]])).toEqual([["e"]]);
    act(() => root.unmount());
  });
});

describe("<select multiple size=3> paging", () => {
  async function picksAfterPaging(presses: readonly CrKeyPress[]): Promise<string[][]> {
    const paged: string[][] = [];
    root = await mount(
      <select id="sel" multiple size={3} defaultValue={["a"]} onChange={(e: CrPicked) => paged.push(valuesOf(e.target))}>
        {["a", "b", "c", "d", "e", "f", "g"].map((value) => (
          <option key={value} value={value} disabled={value === "c"}>
            {value}
          </option>
        ))}
      </select>,
    );
    const select = nodeById("sel");
    for (const [keyName, modifiers] of presses) key(select, keyName, modifiers);

    return paged;
  }

  test("PageDown moves a page of rows less one, skipping disabled rows", async () => {
    expect(await picksAfterPaging([["PageDown"]])).toEqual([["d"]]);
    act(() => root.unmount());
  });

  test("Shift+PageDown extends the range a page down", async () => {
    expect(await picksAfterPaging([["PageDown"], ["PageDown", SHIFT]])).toEqual([["d"], ["d", "e", "f"]]);
    act(() => root.unmount());
  });

  test("PageUp moves back a page", async () => {
    expect(await picksAfterPaging([["PageDown"], ["PageDown", SHIFT], ["PageUp"]])).toEqual([["d"], ["d", "e", "f"], ["d"]]);
    act(() => root.unmount());
  });

  test("PageDown stops at the last row", async () => {
    expect(await picksAfterPaging([["PageDown"], ["PageDown"], ["PageDown"], ["PageDown"]])).toEqual([["d"], ["f"], ["g"]]);
    act(() => root.unmount());
  });
});
