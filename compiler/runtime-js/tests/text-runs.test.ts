import {afterEach, describe, expect, test} from "bun:test";
import {act, type ReactNode} from "react";

import {TEXT_LINE_BREAK} from "../src/reconciler/nested-text.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {hostTree} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {handleById, hostNode, html, installTextStylesPerTest, runsOf} from "./support/text-runs.js";

installJsonHostPerTest();
installTextStylesPerTest();

let root: CrRoot | null = null;

afterEach(() => {
  const mounted = root;
  if (mounted) act(() => mounted.unmount());
  root = null;
});

async function mountText(element: ReactNode): Promise<void> {
  root = await mount(element);
}

async function mountNote(): Promise<void> {
  await mountText(html("p", {id: "p", className: "note"}, "Due ", html("b", {id: "b", className: "bold em"}, "today"), " ok"));
}

describe("text runs", () => {
  test("the owner draws the whole text and has no child nodes", async () => {
    await mountNote();

    expect(hostNode(handleById("p")).props.text).toBe("Due today ok");
    expect(hostNode(handleById("p")).children).toEqual([]);
  });

  test("a nested element becomes a run over its slice of the owner's text", async () => {
    await mountNote();

    expect(runsOf(handleById("p"))).toEqual([[handleById("b"), -1, 4, 9]]);
  });

  test("a span node gets its own resolved style from classes and selectors", async () => {
    await mountNote();

    expect(hostNode(handleById("b")).props).toMatchObject({fontWeight: 700, fontStyle: "italic", color: "#ff0000"});
  });

  test("a span node draws no text of its own", async () => {
    await mountNote();

    expect(hostNode(handleById("b")).props.text).toBeUndefined();
  });

  test("a span node is not attached as a child anywhere", async () => {
    await mountNote();

    const parents = [...hostTree().values()].filter((node) => node.children.includes(handleById("b")));
    expect(parents).toEqual([]);
  });

  test("nested spans record their parent span while plain strings still collapse", async () => {
    await mountText(html("p", {id: "p"}, "a ", html("span", {id: "outer"}, "b ", html("em", {id: "inner"}, "c")), " d"));

    expect(hostNode(handleById("p")).props.text).toBe("a b c d");
    expect(runsOf(handleById("p"))).toEqual([
      [handleById("outer"), -1, 2, 5],
      [handleById("inner"), 0, 4, 5],
    ]);
  });

  test("<br> becomes a forced line break run", async () => {
    await mountText(html("p", {id: "p"}, "one", html("br", {id: "br"}), "two"));

    expect(hostNode(handleById("p")).props.text).toBe(`one${TEXT_LINE_BREAK}two`);
    expect(runsOf(handleById("p"))).toEqual([[handleById("br"), -1, 3, 4]]);
  });
});
