import {describe, expect, test} from "bun:test";

import {ANCESTOR_TABLE} from "./support/ancestor-table.js";
import {handleById} from "./support/registered-nodes.js";
import {box, callCount, installStyleTablePage, propsSentSince, reloadStyleTable, renderTree} from "./support/style-table-page.js";
import {registeredDependentCount} from "../src/reconciler/tree-dependents.js";

const page = installStyleTablePage(ANCESTOR_TABLE);

const themedCard = (theme: string) => box({className: theme}, box({}, box({id: "card", className: "card"})));

describe("descendant rules in a reconciler tree", () => {
  test("a child created before its ancestor was appended gets the descendant rule", async () => {
    await renderTree(box({className: "dark"}, box({id: "card", className: "card"})));

    expect(page.engine.createdProps(handleById("card")).backgroundColor).toBe("#000000");
  });

  test("a child added later under an existing ancestor gets the descendant rule", async () => {
    await renderTree(box({className: "dark"}));
    await renderTree(box({className: "dark"}, box({id: "card", className: "card"})));

    expect(page.engine.createdProps(handleById("card")).backgroundColor).toBe("#000000");
  });

  test("without the ancestor class the plain rule applies", async () => {
    await renderTree(box({className: "light"}, box({id: "card", className: "card"})));

    expect(page.engine.createdProps(handleById("card")).backgroundColor).toBe("#ffffff");
  });

  test("an ancestor losing the class restyles the descendant to the plain rule", async () => {
    await renderTree(themedCard("dark"));
    const from = callCount();

    await renderTree(themedCard("light"));

    expect(propsSentSince(handleById("card"), from)).toEqual([{backgroundColor: "#ffffff"}]);
  });

  test("an ancestor gaining the class restyles the descendant to the descendant rule", async () => {
    await renderTree(themedCard("light"));
    const from = callCount();

    await renderTree(themedCard("dark"));

    expect(propsSentSince(handleById("card"), from)).toEqual([{backgroundColor: "#000000"}]);
  });

  test("an ancestor class change restyles its direct child", async () => {
    await renderTree(box({className: "dark"}, box({id: "card", className: "card"})));
    const from = callCount();

    await renderTree(box({className: "light"}, box({id: "card", className: "card"})));

    expect(propsSentSince(handleById("card"), from)).toEqual([{backgroundColor: "#ffffff"}]);
  });

  test("a child combinator matches the direct child", async () => {
    await renderTree(box({className: "p"}, box({id: "direct", className: "c"})));

    expect(page.engine.createdProps(handleById("direct")).width).toBe(5);
  });

  test("a child combinator skips a deeper descendant", async () => {
    await renderTree(box({className: "p"}, box({}, box({id: "nested", className: "c"}))));

    expect(page.engine.createdProps(handleById("nested")).width).toBeUndefined();
  });

  test("a compound rule applies when the element has both classes", async () => {
    await renderTree(box({id: "both", className: "x y"}));

    expect(page.engine.createdProps(handleById("both")).height).toBe(2);
  });

  test("a compound rule skips an element with one of the classes", async () => {
    await renderTree(box({id: "one", className: "x"}));

    expect(page.engine.createdProps(handleById("one")).height).toBe(1);
  });

  test("removing the dependent stops tracking it", async () => {
    await renderTree(box({className: "dark"}, box({className: "card"})));
    expect(registeredDependentCount()).toBe(1);

    await renderTree(box({className: "dark"}));
    expect(registeredDependentCount()).toBe(0);
  });
});

describe("a style table reload", () => {
  const NIGHT_TABLE = {
    card: {backgroundColor: "#fafafa", _rank: 1},
    ".night .card": {
      backgroundColor: "#222222",
      _rank: 2,
      _target: "card",
      _when: {up: [{classes: ["night"]}]},
    },
  };

  test("restyles mounted nodes with the new table", async () => {
    await renderTree(themedCard("light"));
    const from = callCount();

    reloadStyleTable(NIGHT_TABLE);

    expect(propsSentSince(handleById("card"), from)).toEqual([{backgroundColor: "#fafafa"}]);
  });

  test("re-registers the ancestor classes mounted nodes watch", async () => {
    await renderTree(themedCard("light"));
    reloadStyleTable(NIGHT_TABLE);
    const from = callCount();

    await renderTree(themedCard("night"));

    expect(propsSentSince(handleById("card"), from)).toEqual([{backgroundColor: "#222222"}]);
  });
});
