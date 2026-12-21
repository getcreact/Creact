/** @jsxImportSource ../src */
import {afterEach, describe, expect, spyOn, test} from "bun:test";
import {act, useState} from "react";

import * as options from "../src/reconciler/elements/options.js";
import * as elementStyle from "../src/reconciler/style/element-style.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {hostProps, nodeById, nodeByTag} from "./support/elements.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

afterEach(() => {
  clearHostGlobals("__cr_styles");
  invalidateStyleCache();
});

const ROWS = 40;

const ADDED = 20;

const ROW_IDS = Array.from({length: ROWS + ADDED}, (_, i) => `row-${i}`);

const ODD_ROWS = {
  row: {height: 10},
  "row:nth-child(odd)": {
    height: 20,
    _target: "row",
    _when: {is: {pseudo: [{nth: "child", a: 2, b: 1}]}},
  },
};

let setCount: (count: number) => void = () => {};

function Rows() {
  const [count, set] = useState(ROWS);
  setCount = set;

  return (
    <box id="list">
      {ROW_IDS.slice(0, count).map((id) => (
        <box key={id} id={id} className="row" />
      ))}
    </box>
  );
}

describe("structural restyles run once per commit", () => {
  test("inserting many rows restyles each structural dependent about once", async () => {
    hostGlobals.__cr_styles = ODD_ROWS;
    invalidateStyleCache();
    const root = await mount(<Rows />);
    const resolves = spyOn(elementStyle, "buildPropsForHost");

    await act(async () => {
      setCount(ROWS + ADDED);
    });

    expect(resolves.mock.calls.length).toBeLessThanOrEqual(3 * (ROWS + ADDED));
    expect(hostProps(nodeById(`row-${ROWS}`).hostHandle).height).toBe(20);
    expect(hostProps(nodeById(`row-${ROWS + 1}`).hostHandle).height).toBe(10);

    resolves.mockRestore();
    act(() => root.unmount());
  });
});

const OPTION_NUMBERS = Array.from({length: 30}, (_, i) => i);

let setPrefix: (prefix: string) => void = () => {};

function Picker() {
  const [prefix, set] = useState("a");
  setPrefix = set;

  return (
    <select id="sel" defaultValue="o-3">
      {OPTION_NUMBERS.map((n) => (
        <option key={n} value={`o-${n}`}>
          {`${prefix}-${n}`}
        </option>
      ))}
    </select>
  );
}

describe("a select syncs its label once per commit", () => {
  test("relabelling every option reads the selection once", async () => {
    const root = await mount(<Picker />);
    const reads = spyOn(options, "selectedOption");

    await act(async () => {
      setPrefix("b");
    });

    expect(reads).toHaveBeenCalledTimes(1);
    expect(hostProps(nodeByTag("cr-select-label").hostHandle).text).toBe("b-3");

    reads.mockRestore();
    act(() => root.unmount());
  });

  test("mounting a select with many options reads the selection once", async () => {
    const reads = spyOn(options, "selectedOption");
    const root = await mount(<Picker />);

    expect(reads).toHaveBeenCalledTimes(1);
    expect(hostProps(nodeByTag("cr-select-label").hostHandle).text).toBe("a-3");

    reads.mockRestore();
    act(() => root.unmount());
  });
});
