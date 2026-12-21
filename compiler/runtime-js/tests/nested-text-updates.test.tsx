/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, type ReactNode, useState} from "react";

import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {rootChildNode} from "./support/text-runs.js";

installJsonHostPerTest();

function rootText(): unknown {
  return rootChildNode().props.text;
}

describe("nested text re-flattens on updates", () => {
  test("updating an inner string re-flattens the outer node", async () => {
    let setCount: (n: number) => void = () => {};

    function Counter(): ReactNode {
      const [count, set] = useState(1);
      setCount = set;

      return (
        <text>
          flip <text>{String(count)}</text>
        </text>
      );
    }

    const root = await mount(<Counter />);
    expect(rootText()).toBe("flip 1");

    await act(async () => {
      setCount(2);
    });
    expect(rootText()).toBe("flip 2");

    act(() => root.unmount());
  });

  test("updating a bare text instance inside nested text re-flattens", async () => {
    let setWord: (s: string) => void = () => {};

    function Words(): ReactNode {
      const [word, set] = useState("one");
      setWord = set;

      return (
        <text>
          <text>a</text>
          {word}
        </text>
      );
    }

    const root = await mount(<Words />);
    expect(rootText()).toBe("aone");

    await act(async () => {
      setWord("two");
    });
    expect(rootText()).toBe("atwo");

    act(() => root.unmount());
  });

  test("switching child kinds keeps one text node with the current text", async () => {
    let setMode: (m: number) => void = () => {};
    const modes: ReactNode[] = [
      "plain string",
      <text key="el">element child</text>,
      [<text key="el">element</text>, " + tail"],
      7,
      null,
      <text key="el">
        deep <text>er</text>
      </text>,
      "back",
    ];

    function Switch(): ReactNode {
      const [mode, set] = useState(0);
      setMode = set;

      return <text>{modes[mode]}</text>;
    }

    const root = await mount(<Switch />);
    const texts: unknown[] = [];
    const childCounts: number[] = [];
    for (let mode = 0; mode < modes.length; mode++) {
      await act(async () => {
        setMode(mode);
      });
      texts.push(rootText() ?? "");
      childCounts.push(rootChildNode().children.length);
    }

    expect(texts).toEqual(["plain string", "element child", "element + tail", "7", "", "deep er", "back"]);
    expect(childCounts).toEqual([0, 0, 0, 0, 0, 0, 0]);

    act(() => root.unmount());
  });

  test("adding and removing nested elements keeps the string in order", async () => {
    let setItems: (items: string[]) => void = () => {};

    function List(): ReactNode {
      const [items, set] = useState(["a", "c"]);
      setItems = set;

      return (
        <text>
          {items.map((s) => (
            <text key={s}>{s}</text>
          ))}
        </text>
      );
    }

    const root = await mount(<List />);
    expect(rootText()).toBe("ac");

    await act(async () => {
      setItems(["a", "b", "c"]);
    });
    expect(rootText()).toBe("abc");

    await act(async () => {
      setItems(["c"]);
    });
    expect(rootText()).toBe("c");

    act(() => root.unmount());
  });

  test("a nested child vanishing without the outer props changing re-flattens", async () => {
    let setShown: (v: boolean) => void = () => {};

    function Maybe(): ReactNode {
      const [shown, set] = useState(true);
      setShown = set;

      return shown ? <text>here</text> : null;
    }

    const root = await mount(
      <text>
        <Maybe />
      </text>,
    );
    expect(rootText()).toBe("here");

    await act(async () => {
      setShown(false);
    });
    expect(rootText() ?? "").toBe("");

    await act(async () => {
      setShown(true);
    });
    expect(rootText()).toBe("here");

    act(() => root.unmount());
  });
});
