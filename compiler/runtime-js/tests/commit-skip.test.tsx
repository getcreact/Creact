/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, type Mock, spyOn, test} from "bun:test";
import {act, type ReactNode, useState} from "react";

import * as elementStyle from "../src/reconciler/style/element-style.js";
import {engine, input, installJsonHostPerTest} from "./support/json-host.js";
import {handleById} from "./support/registered-nodes.js";
import {createTestRoot} from "./support/render.js";

installJsonHostPerTest();

let resolves: Mock<typeof elementStyle.buildPropsForHost>;

beforeEach(() => {
  resolves = spyOn(elementStyle, "buildPropsForHost");
});

afterEach(() => {
  resolves.mockRestore();
});

const CLICK = {type: "click", x: 0, y: 0, localX: 0, localY: 0, tw: 1, th: 1, button: 0};

let rerender: (next: number) => void = () => {};

function Frame({render}: {render: (tick: number) => ReactNode}) {
  const [tick, setTick] = useState(0);
  rerender = setTick;

  return <>{render(tick)}</>;
}

async function mount(render: (tick: number) => ReactNode) {
  const root = await createTestRoot();
  await act(async () => {
    root.render(<Frame render={render} />);
  });

  return root;
}

async function tickTo(tick: number): Promise<{restyles: number; setProps: number}> {
  resolves.mockClear();
  const before = engine.callsOf("setProps").length;
  await act(async () => {
    rerender(tick);
  });

  return {
    restyles: resolves.mock.calls.length,
    setProps: engine.callsOf("setProps").length - before,
  };
}

describe("commits with unchanged props skip style resolution", () => {
  test("a re-render with identical props does not restyle", async () => {
    const root = await mount(() => <box className="a" style={{width: 10}} />);

    expect(await tickTo(1)).toEqual({restyles: 0, setProps: 0});

    act(() => root.unmount());
  });

  test("a new children array of elements and text does not restyle the parent", async () => {
    const root = await mount(() => (
      <text className="p">
        lead <text className="s">bold</text> tail {7}
      </text>
    ));

    expect(await tickTo(1)).toEqual({restyles: 0, setProps: 0});

    act(() => root.unmount());
  });

  test("a changed collapsed text child is sent", async () => {
    const root = await mount((tick) => <text id="label">count {tick}</text>);

    expect((await tickTo(1)).setProps).toBe(1);
    expect(engine.lastPropsSentTo(handleById("label")).text).toBe("count 1");

    act(() => root.unmount());
  });

  test("a changed className restyles", async () => {
    const root = await mount((tick) => <box className={tick ? "a b" : "a"} />);

    expect((await tickTo(1)).restyles).toBeGreaterThan(0);

    act(() => root.unmount());
  });

  test("a changed inline style value restyles and is sent", async () => {
    const root = await mount((tick) => <box style={{width: 10 + tick}} />);

    const {restyles, setProps} = await tickTo(1);
    expect(restyles).toBeGreaterThan(0);
    expect(setProps).toBe(1);

    act(() => root.unmount());
  });

  test("a changed text child inside a parent's children array is sent without restyling", async () => {
    const root = await mount((tick) => (
      <text id="owner">
        count {tick} <text>x</text>
      </text>
    ));

    const {restyles, setProps} = await tickTo(1);
    expect(restyles).toBe(0);
    expect(setProps).toBeGreaterThan(0);
    expect(engine.lastPropsSentTo(handleById("owner")).text).toBe("count 1 x");

    act(() => root.unmount());
  });

  test("a new event handler is used without restyling", async () => {
    const seen: number[] = [];
    const root = await mount((tick) => <box id="target" onClick={() => seen.push(tick)} />);

    expect(await tickTo(1)).toEqual({restyles: 0, setProps: 0});
    await act(async () => {
      input.send(handleById("target"), CLICK);
    });
    expect(seen).toEqual([1]);

    act(() => root.unmount());
  });

  test("a new ref callback is still attached by React without restyling", async () => {
    const attached: number[] = [];
    const root = await mount((tick) => (
      <box
        ref={(el: unknown) => {
          if (el) attached.push(tick);
        }}
      />
    ));

    expect(await tickTo(1)).toEqual({restyles: 0, setProps: 0});
    expect(attached).toEqual([0, 1]);

    act(() => root.unmount());
  });
});
