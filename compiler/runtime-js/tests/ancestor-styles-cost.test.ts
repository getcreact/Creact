import {describe, expect, test} from "bun:test";
import type {ReactNode} from "react";

import {contextMatchCount} from "../src/reconciler/style/context-match.js";
import {ANCESTOR_TABLE} from "./support/ancestor-table.js";
import {handleById} from "./support/registered-nodes.js";
import {loadStyleTable} from "./support/style-globals.js";
import {box, installStyleTablePage, renderTree} from "./support/style-table-page.js";
import {registeredDependentCount} from "../src/reconciler/tree-dependents.js";

const page = installStyleTablePage(ANCESTOR_TABLE);

const MANY = 5000;

const manyBoxes = (className: string): ReactNode => box({}, ...Array.from({length: MANY}, (_, i) => box({key: i, className})));

describe("ancestor rules cost nothing for elements that do not use them", () => {
  test("a table without ancestor rules never runs the matcher", async () => {
    loadStyleTable({plain: {width: 1}, "plain:hover": {width: 2}});
    const before = contextMatchCount();

    await renderTree(manyBoxes("plain"));

    expect(contextMatchCount()).toBe(before);
  });

  test("a table without ancestor rules registers no dependents", async () => {
    loadStyleTable({plain: {width: 1}, "plain:hover": {width: 2}});

    await renderTree(manyBoxes("plain"));

    expect(registeredDependentCount()).toBe(0);
  });

  test("classes that no ancestor rule targets never run the matcher", async () => {
    const before = contextMatchCount();

    await renderTree(manyBoxes("x-unrelated"));

    expect(contextMatchCount()).toBe(before);
  });

  test("classes that no ancestor rule targets register no dependents", async () => {
    await renderTree(manyBoxes("x-unrelated"));

    expect(registeredDependentCount()).toBe(0);
  });

  test("an attribute rule runs the matcher only for elements carrying the attribute", async () => {
    loadStyleTable({
      '[data-state="open"]': {
        width: 3,
        _target: "*",
        _when: {is: {attrs: [["data-state", "=", "open"]]}},
      },
    });
    const before = contextMatchCount();

    await renderTree(box({}, box({id: "open", "data-state": "open"}), manyBoxes("plain")));

    expect(contextMatchCount() - before).toBe(1);
    expect(page.engine.createdProps(handleById("open")).width).toBe(3);
  });
});
