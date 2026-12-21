/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {rootChildNode} from "./support/text-runs.js";

installJsonHostPerTest();

function rootText(): unknown {
  return rootChildNode().props.text;
}

describe("the text prop", () => {
  test("a childless text element draws its text prop", async () => {
    const root = await mount(<text text="hello from creact" />);

    expect(rootText()).toBe("hello from creact");

    act(() => root.unmount());
  });

  test("an update to the text prop reaches the host", async () => {
    let setLabel: (label: string) => void = () => {};
    function Label() {
      const [label, set] = useState("one");
      setLabel = set;

      return <text text={label} />;
    }
    const root = await mount(<Label />);

    await act(async () => setLabel("two"));

    expect(rootText()).toBe("two");

    act(() => root.unmount());
  });

  test("a text prop nested inside a text element joins the outer string", async () => {
    const root = await mount(
      <text>
        a <text text="b" />
      </text>,
    );

    expect(rootText()).toBe("a b");

    act(() => root.unmount());
  });

  test("children that render nothing leave the text prop in place", async () => {
    const root = await mount(<text text="prop">{false}</text>);

    expect(rootText()).toBe("prop");

    act(() => root.unmount());
  });

  test("children that stop rendering clear the text", async () => {
    let setName: (name: string | null) => void = () => {};
    function Name() {
      const [name, set] = useState<string | null>("a");
      setName = set;

      return <text>{name}</text>;
    }
    const root = await mount(<Name />);

    await act(async () => setName(null));

    expect(rootText() ?? "").toBe("");

    act(() => root.unmount());
  });

  test("children take over from the text prop when both are given", async () => {
    const root = await mount(<text text="prop">children</text>);

    expect(rootText()).toBe("children");

    act(() => root.unmount());
  });
});
