/** @jsxImportSource ../src */
import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act} from "react";

import {setLinkNavigator} from "../src/reconciler/elements/link.js";
import {click, key, nodeById} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

let went: string[];

beforeEach(() => {
  went = [];
  setLinkNavigator((href) => {
    went.push(href);

    return true;
  });
});

afterEach(() => {
  setLinkNavigator(null);
});

describe("links", () => {
  test("a click goes to the registered navigator", async () => {
    const root = await mount(
      <a id="in" href="/page/1">
        Board
      </a>,
    );

    click(nodeById("in"));

    expect(went).toEqual(["/page/1"]);
    act(() => root.unmount());
  });

  test("Enter on a link goes to the registered navigator", async () => {
    const root = await mount(
      <a id="in" href="/page/1">
        Board
      </a>,
    );

    key(nodeById("in"), "Enter");

    expect(went).toEqual(["/page/1"]);
    act(() => root.unmount());
  });

  test("preventDefault in the click handler stops the navigation", async () => {
    const root = await mount(
      <a id="stop" href="/x" onClick={(e: {preventDefault(): void}) => e.preventDefault()}>
        X
      </a>,
    );

    click(nodeById("stop"));

    expect(went).toEqual([]);
    act(() => root.unmount());
  });

  test("an external link opens through window.open", async () => {
    setLinkNavigator(null);
    const opened: string[] = [];
    const g = globalThis as {open?: unknown};
    const saved = g.open;
    g.open = (url: string) => void opened.push(url);
    try {
      const root = await mount(
        <a id="ext" href="https://example.com">
          Out
        </a>,
      );
      click(nodeById("ext"));
      act(() => root.unmount());
    } finally {
      g.open = saved;
    }

    expect(opened).toEqual(["https://example.com"]);
  });
});
