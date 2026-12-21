/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {hostTree} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {hostNode, rootChildHandle, rootChildNode} from "./support/text-runs.js";

installJsonHostPerTest();

describe("nested text flattens into one native text node", () => {
  test("a nested text element joins the outer string", async () => {
    const root = await mount(
      <text>
        outer <text className="x">inner</text> tail
      </text>,
    );

    expect(rootChildNode()).toMatchObject({props: {text: "outer inner tail"}, children: []});

    act(() => root.unmount());
  });

  test("three levels of nesting read in document order", async () => {
    const root = await mount(
      <text>
        a{" "}
        <text>
          b{" "}
          <text>
            c <text>d</text>
          </text>
        </text>
      </text>,
    );

    expect(rootChildNode()).toMatchObject({props: {text: "a b c d"}, children: []});

    act(() => root.unmount());
  });

  test("only the outer text is in the tree; nested elements are detached span nodes", async () => {
    const root = await mount(
      <text>
        x <text>y</text> {3}
      </text>,
    );

    const owner = rootChildHandle();
    const spans = [...hostTree()].filter(([handle, node]) => node.type === "text" && handle !== owner).map(([handle]) => handle);
    expect(rootChildNode()).toMatchObject({props: {text: "x y 3", textRuns: `${spans.join()},-1,2,3`}, children: []});
    expect(spans).toHaveLength(1);
    expect(spans.map((span) => hostNode(span).props.text)).toEqual([undefined]);

    act(() => root.unmount());
  });

  test("text inside a box still becomes its own native text node", async () => {
    const root = await mount(
      <box>
        <text>solo</text>
      </box>,
    );

    const box = rootChildNode();
    expect(box.type).toBe("box");
    expect(box.children.map((child) => hostNode(child).props.text)).toEqual(["solo"]);

    act(() => root.unmount());
  });
});
