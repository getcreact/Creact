/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, type Mock, spyOn, test} from "bun:test";
import {act, type ReactNode, useState} from "react";

import type {CrInstance} from "../src/reconciler/instance-types.js";
import {hostPropsFor} from "../src/reconciler/nested-text.js";
import * as elementStyle from "../src/reconciler/style/element-style.js";
import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {rootChildHandle} from "./support/text-runs.js";

installJsonHostPerTest();

let resolves: Mock<typeof elementStyle.buildPropsForHost>;

beforeEach(() => {
  resolves = spyOn(elementStyle, "buildPropsForHost");
});

afterEach(() => {
  resolves.mockRestore();
  clearHostGlobals("__cr_styles");
  invalidateStyleCache();
});

let setWord: (word: string) => void = () => {};

function Words({render}: {render: (word: string) => ReactNode}): ReactNode {
  const [word, set] = useState("one");
  setWord = set;

  return render(word);
}

async function mountOwner(owner: (inner: ReactNode) => ReactNode, inner: (word: string) => ReactNode) {
  return mount(owner(<Words render={inner} />));
}

async function changeWord(word: string): Promise<{restyles: number; sent: object[]}> {
  resolves.mockClear();
  const from = engine.calls.length;
  await act(async () => {
    setWord(word);
  });
  const sent = engine.calls
    .slice(from)
    .filter((c) => c.op === "setProps" && c.args[0] === rootChildHandle())
    .map((c) => JSON.parse(c.args[1] as string) as object);

  return {restyles: resolves.mock.calls.length, sent};
}

describe("a text owner refreshes only its text when a descendant's text changes", () => {
  test("a bare text child change sends the new text without restyling the owner", async () => {
    const root = await mountOwner(
      (inner) => (
        <text className="p">
          <text>a</text>
          {inner}
        </text>
      ),
      (word) => word,
    );

    expect(await changeWord("two")).toEqual({restyles: 0, sent: [{text: "atwo"}]});

    act(() => root.unmount());
  });

  test("a span's text change restyles the span only and moves the runs", async () => {
    const root = await mountOwner(
      (inner) => <text className="p">x {inner} y</text>,
      (word) => <text className="s">{word}</text>,
    );

    const {restyles, sent} = await changeWord("three");
    expect(restyles).toBe(1);
    expect(sent).toEqual([{text: "x three y", textRuns: expect.anything()}]);

    act(() => root.unmount());
  });

  test("an owner whose style reads its children still restyles", async () => {
    hostGlobals.__cr_styles = {
      p: {width: 1},
      "p:has(> .s)": {
        width: 2,
        _target: "p",
        _when: {is: {has: [{rel: "child", sel: {self: ["s"]}}]}},
      },
    };
    invalidateStyleCache();
    const root = await mountOwner(
      (inner) => (
        <text className="p">
          <text className="s">a</text>
          {inner}
        </text>
      ),
      (word) => word,
    );

    const {restyles, sent} = await changeWord("two");
    expect(restyles).toBeGreaterThan(0);
    expect(sent).toEqual([{text: "atwo"}]);

    act(() => root.unmount());
  });
});

describe("hostPropsFor", () => {
  function box(parent: unknown): CrInstance {
    return {
      type: "box",
      kind: "element",
      hostHandle: 0,
      rawProps: {},
      classKey: "",
      hostProps: {},
      parent,
      children: [],
      handlers: null,
      variantState: {},
      hasVariants: false,
      hidden: false,
      svg: null,
    } as unknown as CrInstance;
  }

  function boxCountingAncestorReads(): {node: CrInstance; reads: () => number} {
    let reads = 0;
    const parent = box(null);
    Object.defineProperty(parent, "parent", {
      get() {
        reads++;

        return null;
      },
    });

    return {node: box(parent), reads: () => reads};
  }

  test("a box that draws no text does not look for a text owner", () => {
    const {node, reads} = boxCountingAncestorReads();

    hostPropsFor(node);

    expect(reads()).toBe(0);
  });
});
