import {beforeEach, describe, expect, test} from "bun:test";
import type {ReactNode} from "react";

import installContextMatcher from "../src/reconciler/style/install-context-matcher.js";
import {handleById} from "./support/registered-nodes.js";
import {box, installStyleTablePage, renderTree} from "./support/style-table-page.js";

const page = installStyleTablePage({
  box: {width: 8, _rank: 1},
  "box-lit": {width: 10, backgroundColor: "#38bdf8", _rank: 2},
  card: {backgroundColor: "#ffffff", _rank: 3},
  "card:hover": {opacity: 0.5, _rank: 4},
  ".dark .card": {
    backgroundColor: "#000000",
    _rank: 5,
    _target: "card",
    _when: {up: [{classes: ["dark"]}]},
  },
});

beforeEach(() => {
  installContextMatcher();
});

function clearCalls(): void {
  page.engine.calls.length = 0;
}

function mergedPropsSent(id: string): Record<string, unknown> {
  return Object.assign({}, ...page.engine.propsSentTo(handleById(id)));
}

const classedBox = (className: string): ReactNode => box({id: "box", className});

const themedCard = (outer: string): ReactNode => box({className: outer}, box({id: "card", className: "card"}));

describe("an element update restyles", () => {
  test("the element when a class is added", async () => {
    await renderTree(classedBox("box"));
    clearCalls();

    await renderTree(classedBox("box box-lit"));

    expect(mergedPropsSent("box")).toEqual({width: 10, backgroundColor: "#38bdf8"});
  });

  test("the element when a class is removed, clearing what it set", async () => {
    await renderTree(classedBox("box box-lit"));
    clearCalls();

    await renderTree(classedBox("box"));

    expect(mergedPropsSent("box")).toEqual({width: 8, backgroundColor: null});
  });

  test("a descendant when an ancestor gains a class it depends on", async () => {
    await renderTree(themedCard("light"));
    clearCalls();

    await renderTree(themedCard("dark"));

    expect(mergedPropsSent("card")).toEqual({backgroundColor: "#000000"});
  });

  test("a descendant when an ancestor loses a class it depends on", async () => {
    await renderTree(themedCard("dark"));
    clearCalls();

    await renderTree(themedCard("light"));

    expect(mergedPropsSent("card")).toEqual({backgroundColor: "#ffffff"});
  });

  test("an element whose class update gained a hover variant shows it on hover", async () => {
    await renderTree(box({id: "card", className: "box"}));
    await renderTree(box({id: "card", className: "card"}));
    clearCalls();

    page.input.send(handleById("card"), {type: "pointerEnter"});

    expect(mergedPropsSent("card")).toEqual({opacity: 0.5});
  });

  test("an element whose class update gained a hover variant clears it on leave", async () => {
    await renderTree(box({id: "card", className: "box"}));
    await renderTree(box({id: "card", className: "card"}));
    page.input.send(handleById("card"), {type: "pointerEnter"});
    clearCalls();

    page.input.send(handleById("card"), {type: "pointerLeave"});

    expect(mergedPropsSent("card")).toEqual({opacity: null});
  });

  test("nothing on the parent when only its element children re-render", async () => {
    const list = (className: string): ReactNode =>
      box(
        {id: "list", className: "box"},
        Array.from({length: 3}, (_, i) => box({key: i, className})),
      );
    await renderTree(list("card"));
    clearCalls();

    await renderTree(list("box"));

    expect(page.engine.propsSentTo(handleById("list"))).toEqual([]);
  });
});
