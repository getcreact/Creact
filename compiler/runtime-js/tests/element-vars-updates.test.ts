import {describe, expect, test} from "bun:test";
import type {ReactNode} from "react";

import {contextMatchCount} from "../src/reconciler/style/context-match.js";
import {card, ELEMENT_VARS_TABLE, installElementVarsPage, propsOf} from "./support/element-vars-table.js";
import {hostGlobals} from "./support/globals.js";
import {box, reloadStyleTable, renderTree} from "./support/style-table-page.js";

installElementVarsPage();

const themed = (theme: string) => box({className: theme}, box({}, card()));

const themedPanel = (theme: string) => box({className: theme}, box({className: "panel"}, card()));

describe("element variables follow changes", () => {
  test("switching the ancestor's variable class re-resolves the descendants", async () => {
    await renderTree(themed("dark"));

    await renderTree(themed("alt"));

    expect(propsOf("card").backgroundColor).toBe("#333333");
  });

  test("dropping the ancestor's variable class falls back to the global value", async () => {
    await renderTree(themed("alt"));

    await renderTree(themed(""));

    expect(propsOf("card").backgroundColor).toBe("#ffffff");
  });

  test("an ancestor-selector variable follows its ancestor's className", async () => {
    await renderTree(themedPanel("dark"));

    await renderTree(themedPanel(""));

    expect(propsOf("card").backgroundColor).toBe("#ffffff");
  });

  test("an inline custom property is inherited", async () => {
    await renderTree(box({style: {"--bg": "#123456"}}, card()));

    expect(propsOf("card").backgroundColor).toBe("#123456");
  });

  test("a changed inline custom property restyles the descendants", async () => {
    await renderTree(box({style: {"--bg": "#123456"}}, card()));

    await renderTree(box({style: {"--bg": "#654321"}}, card()));

    expect(propsOf("card").backgroundColor).toBe("#654321");
  });

  test("a global variable change still restyles element-variable readers", async () => {
    await renderTree(box({}, card()));

    hostGlobals.__cr_vars = {bg: "#abcdef"};
    globalThis.__cr_onVarsChanged?.();

    expect(propsOf("card").backgroundColor).toBe("#abcdef");
  });

  test("a table reload that makes a variable non-inherited stops it reaching descendants", async () => {
    await renderTree(box({className: "thin"}, box({id: "child", className: "edged"})));
    expect(propsOf("child").borderTopWidth).toBe(1);

    reloadStyleTable({...ELEMENT_VARS_TABLE, thin: {"--t": "1px", _local: ["--t"]}});

    expect(propsOf("child").borderTopWidth).toBe(3);
  });

  test("changing an outer variable restyles each nested variable definer once", async () => {
    const depth = 30;
    let chain: ReactNode = null;
    for (let i = 0; i < depth; i++) chain = box({className: "lvl"}, chain);
    await renderTree(box({className: "dark"}, chain));
    const before = contextMatchCount();

    await renderTree(box({className: "alt"}, chain));

    expect(contextMatchCount() - before).toBeLessThanOrEqual(depth);
  });
});
