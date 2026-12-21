import {afterEach, beforeEach, describe, expect, test} from "bun:test";

import {getDocument} from "../src/web/dom.js";
import {WebEngine} from "../src/web/engine/engine.js";
import FIXTURE from "./fixtures/var-number-format.json";
import {clearHostGlobals} from "./support/globals.js";
import type {StubElement} from "./support/stub-element.js";
import {installStubWindow, type StubWindow} from "./support/stub-window.js";

let win: StubWindow;

beforeEach(() => {
  win = installStubWindow();
});

afterEach(() => {
  win.restore();
  clearHostGlobals("__cr_vars");
});

function createEngine(): WebEngine {
  return new WebEngine({document: getDocument(), stage: win.doc.createElement("div"), assetsBase: "/"});
}

function styleOf(engine: WebEngine, handle: number): Record<string, string> {
  const node = engine.node(handle);
  if (!node) throw new Error(`no node for handle ${handle}`);

  return (node.element as unknown as StubElement).style.props;
}

describe("web engine style diffing", () => {
  test("a longhand wins over the shorthand it overlaps", () => {
    const engine = createEngine();
    const box = engine.createPrimitive("box", JSON.stringify({padding: "1px 2px", paddingLeft: 5}));

    expect(styleOf(engine, box)["padding-left"]).toBe("5px");
  });

  test("removing a shorthand keeps a longhand that is still set", () => {
    const engine = createEngine();
    const box = engine.createPrimitive("box", JSON.stringify({padding: "1px 2px", paddingLeft: 5}));

    engine.setProps(box, JSON.stringify({padding: null}));

    expect(styleOf(engine, box)).toEqual({"padding-left": "5px"});
  });

  test("removing a longhand falls back to the shorthand that is still set", () => {
    const engine = createEngine();
    const box = engine.createPrimitive("box", JSON.stringify({padding: "1px 2px", paddingLeft: 5}));

    engine.setProps(box, JSON.stringify({paddingLeft: null}));

    expect(styleOf(engine, box)).toEqual({
      "padding-top": "1px",
      "padding-right": "2px",
      "padding-bottom": "1px",
      "padding-left": "2px",
    });
  });
});

describe("web engine setVars", () => {
  test("numbers are written the way the native engine writes them", () => {
    const engine = createEngine();
    const vars = Object.fromEntries(FIXTURE.map((row, index) => [`n${index}`, row.value]));

    engine.setVars(JSON.stringify(vars), true);

    const written = globalThis.__cr_vars as Record<string, string>;
    const pairs = FIXTURE.map((row, index) => `${row.value} -> ${written[`n${index}`]}`);
    expect(pairs).toEqual(FIXTURE.map((row) => `${row.value} -> ${row.text}`));
  });
});

describe("web engine destroyPrimitive", () => {
  function textWithChild(engine: WebEngine): {parent: number; child: number} {
    const parent = engine.createPrimitive("text", JSON.stringify({text: "before"}));
    const child = engine.createPrimitive("box", "{}");
    engine.appendChild(parent, child);

    return {parent, child};
  }

  test("drops the destroyed node from its parent's children", () => {
    const engine = createEngine();
    const {parent, child} = textWithChild(engine);
    engine.destroyPrimitive(child);

    expect(engine.node(parent)?.children).toEqual([]);
  });

  test("lets a text parent show its text again once its child is destroyed", () => {
    const engine = createEngine();
    const {parent, child} = textWithChild(engine);
    engine.destroyPrimitive(child);
    engine.setProps(parent, JSON.stringify({text: "after"}));

    expect((engine.node(parent)?.element as unknown as StubElement | undefined)?.textContent).toBe("after");
  });
});
