/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {isDefaultPrevented} from "../src/reconciler/input-verdict.js";
import {hostProps, key, nodeById} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

type Change = {target: {value: string}};

async function valuesAfterKeys(field: Record<string, unknown>, keys: readonly string[]): Promise<string[]> {
  const values: string[] = [];
  const root = await mount(<input id="n" type="number" {...field} onChange={(e: Change) => values.push(e.target.value)} />);
  const node = nodeById("n");
  for (const keyName of keys) key(node, keyName);
  act(() => root.unmount());

  return values;
}

describe("number input", () => {
  test("is a decimal text input", async () => {
    const root = await mount(<input id="n" type="number" />);
    const field = nodeById("n");

    expect(field.type).toBe("textinput");
    expect(field.rawProps.inputMode).toBe("decimal");
    act(() => root.unmount());
  });

  test("ArrowUp and Down step within min and max", async () => {
    expect(await valuesAfterKeys({min: 0, max: 2, defaultValue: "1"}, ["ArrowUp", "ArrowUp", "Down"])).toEqual(["2", "1"]);
  });

  test("a step key has its default prevented", async () => {
    const root = await mount(<input id="n" type="number" defaultValue="1" />);

    expect(isDefaultPrevented(key(nodeById("n"), "ArrowUp"))).toBe(true);
    act(() => root.unmount());
  });

  test("the field shows the stepped value", async () => {
    const root = await mount(<input id="n" type="number" min={0} max={2} defaultValue="1" />);
    const field = nodeById("n");

    key(field, "ArrowUp");
    key(field, "Down");

    expect(hostProps(field.hostHandle).value).toBe("1");
    act(() => root.unmount());
  });

  test("a step that validation rejects falls back to the default step", async () => {
    expect(await valuesAfterKeys({step: "2px", defaultValue: "0"}, ["ArrowUp"])).toEqual(["1"]);
  });

  test("a value between steps moves to the next step in the key's direction", async () => {
    expect(await valuesAfterKeys({step: 0.1, defaultValue: "1.55"}, ["ArrowUp", "ArrowUp", "ArrowDown"])).toEqual(["1.6", "1.7", "1.6"]);
  });

  test("ArrowUp from a value between whole steps lands on the step above", async () => {
    expect(await valuesAfterKeys({defaultValue: "1.5"}, ["ArrowUp"])).toEqual(["2"]);
  });
});

describe("number field step", () => {
  test("a negative step falls back to the default step of 1", async () => {
    expect(await valuesAfterKeys({step: -2, defaultValue: "3"}, ["ArrowUp", "ArrowDown", "ArrowDown"])).toEqual(["4", "3", "2"]);
  });
});
