import {afterEach, describe, expect, test} from "bun:test";
import {act, createElement, type ReactNode, useState} from "react";

import {elementForHandle} from "../src/dom/element.js";
import type {CrRoot} from "../src/reconciler/root.js";
import {hostGlobals} from "./support/globals.js";
import {engine, input, installJsonHostPerTest} from "./support/json-host.js";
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

describe("text run updates", () => {
  let setWord: (word: string) => void = () => {};
  let setBold: (bold: boolean) => void = () => {};
  let setShown: (shown: boolean) => void = () => {};

  function Label(): ReactNode {
    const [word, changeWord] = useState("soon");
    const [bold, changeBold] = useState(false);
    const [shown, changeShown] = useState(true);
    setWord = changeWord;
    setBold = changeBold;
    setShown = changeShown;

    return html("p", {id: "p"}, "Due ", shown ? html("b", {id: "b", className: bold ? "bold" : ""}, word) : null);
  }

  async function mountLabel(): Promise<void> {
    root = await mount(createElement(Label));
  }

  test("a span's text change moves the owner's text and run", async () => {
    await mountLabel();
    const b = handleById("b");
    expect(runsOf(handleById("p"))).toEqual([[b, -1, 4, 8]]);

    await act(async () => setWord("today!"));

    expect(hostNode(handleById("p")).props.text).toBe("Due today!");
    expect(runsOf(handleById("p"))).toEqual([[b, -1, 4, 10]]);
  });

  test("a span's style change reaches the span node", async () => {
    await mountLabel();

    await act(async () => setBold(true));

    expect(hostNode(handleById("b")).props.fontWeight).toBe(700);
  });

  test("removing a span destroys its node and drops it from the owner", async () => {
    await mountLabel();
    const b = handleById("b");

    await act(async () => setShown(false));

    expect(engine.liveHandles().has(b)).toBe(false);
    expect(hostNode(handleById("p")).props.text).toBe("Due ");
    expect(hostNode(handleById("p")).props.textRuns).toBeUndefined();
  });
});

describe("text run input", () => {
  async function mountLink(order: string[]): Promise<void> {
    root = await mount(html("p", {id: "p", onClick: () => order.push("p")}, "Read the ", html("a", {id: "a", href: "#docs", className: "link", onClick: () => order.push("a")}, "docs")));
  }

  test("a click on a span fires its handler, then bubbles to the owner", async () => {
    const order: string[] = [];
    await mountLink(order);

    act(() => {
      input.send(handleById("a"), {type: "click", button: 0, x: 1, y: 1, path: [handleById("a"), handleById("p")]});
    });

    expect(order).toEqual(["a", "p"]);
  });

  test("a span gets its own resolved cursor", async () => {
    await mountLink([]);

    expect(hostNode(handleById("a")).props.cursor).toBe("pointer");
  });

  test("hovering a span applies its :hover style", async () => {
    await mountLink([]);

    act(() => {
      input.send(handleById("a"), {type: "pointerEnter", x: 1, y: 1});
    });

    expect(hostNode(handleById("a")).props.color).toBe("#00ff00");
  });
});

describe("span geometry", () => {
  async function mountWrappedSpan() {
    hostGlobals.__cr_native = {
      getNodeRect: () => ({x: 0, y: 0, w: 50, h: 40}),
      getNodeClientRects: () => [
        {x: 30, y: 0, w: 20, h: 20},
        {x: 0, y: 20, w: 15, h: 20},
      ],
    };
    root = await mount(html("p", {id: "p"}, "a long ", html("span", {id: "s"}, "wrapped words")));
    const span = elementForHandle(handleById("s"));
    if (!span) throw new Error("the span has no element");

    return span;
  }

  test("getClientRects returns one rect per line from the engine", async () => {
    const span = await mountWrappedSpan();

    expect(span.getClientRects().map((r) => [r.x, r.y, r.width])).toEqual([
      [30, 0, 20],
      [0, 20, 15],
    ]);
  });

  test("getBoundingClientRect comes from the node rect", async () => {
    const span = await mountWrappedSpan();

    expect(span.getBoundingClientRect().width).toBe(50);
  });
});
