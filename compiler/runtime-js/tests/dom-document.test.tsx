/** @jsxImportSource ../src */
import {beforeEach, describe, expect, test} from "bun:test";

import {creactDocument} from "../src/dom/document.js";
import {installDomGlobals} from "../src/dom/install.js";
import {CrIntersectionObserver} from "../src/dom/observers/intersection-observer.js";
import {CrMutationObserver} from "../src/dom/observers/mutation-observer.js";
import {CrResizeObserver} from "../src/dom/observers/resize-observer.js";
import {$, input, installDomElementHarness, mount, native, rowsPage} from "./support/dom-element-harness.js";
import {handleById} from "./support/registered-nodes.js";

installDomElementHarness();

type CrWindowState = {focused: boolean; hidden: boolean} | null;

describe("the document over a mounted tree", () => {
  beforeEach(async () => {
    await mount(rowsPage());
  });

  test("getElementById finds an element, or null", () => {
    expect([creactDocument.getElementById("c"), creactDocument.getElementById("nope")]).toEqual([$("c"), null]);
  });

  test("querySelector and querySelectorAll search the whole tree", () => {
    expect(creactDocument.querySelector("button")).toBe($("btn"));
    expect(creactDocument.querySelectorAll("li")).toHaveLength(5);
  });

  test("body is a BODY element holding the app", () => {
    expect(creactDocument.body?.tagName).toBe("BODY");
    expect(creactDocument.body?.children[0]).toBe($("page"));
  });

  test("documentElement is the body", () => {
    expect(creactDocument.documentElement).toBe(creactDocument.body);
  });

  test("contains a mounted element, which names it as its ownerDocument", () => {
    expect(creactDocument.contains($("a"))).toBe(true);
    expect($("a").ownerDocument).toBe(creactDocument);
  });

  test("createElement is not supported", () => {
    expect(() => creactDocument.createElement("div")).toThrow(/not supported/);
  });

  test("hasFocus() is true without a window state from the engine", () => {
    expect(creactDocument.hasFocus()).toBe(true);
  });

  test("hasFocus() follows the engine's window state", () => {
    let state: CrWindowState = {focused: false, hidden: true};
    (native as unknown as {getWindowState(): CrWindowState}).getWindowState = () => state;
    const whileUnfocused = creactDocument.hasFocus();
    state = {focused: true, hidden: false};

    expect([whileUnfocused, creactDocument.hasFocus()]).toEqual([false, true]);
  });

  test("activeElement is the body when nothing is focused", () => {
    expect(creactDocument.activeElement).toBe(creactDocument.body);
  });

  test("activeElement follows focus", () => {
    input.send(handleById("field"), {type: "focus", cause: "keyboard"});

    expect(creactDocument.activeElement).toBe($("field"));
  });

  test("activeElement returns to the body on blur", () => {
    input.send(handleById("field"), {type: "focus", cause: "keyboard"});
    input.send(handleById("field"), {type: "blur"});

    expect(creactDocument.activeElement).toBe(creactDocument.body);
  });
});

describe("installDomGlobals", () => {
  test("adds the document methods to a native global's document and keeps its fields", () => {
    const g: Record<string, unknown> = {window: {}, document: {hidden: false}};
    installDomGlobals(g);
    const doc = g.document as typeof creactDocument & {hidden: boolean};

    expect(doc.hidden).toBe(false);
    expect(typeof doc.getElementById).toBe("function");
  });

  test("installs the observer classes on a native global", () => {
    const g: Record<string, unknown> = {window: {}};
    installDomGlobals(g);

    expect([g.ResizeObserver, g.IntersectionObserver, g.MutationObserver]).toEqual([CrResizeObserver, CrIntersectionObserver, CrMutationObserver]);
  });

  test("leaves a browser's document and observers alone", () => {
    const browser = {nodeType: 9, createElement: () => null};
    const web: Record<string, unknown> = {window: {}, document: browser, ResizeObserver: Map};
    installDomGlobals(web);

    expect([web.document, web.ResizeObserver]).toEqual([browser, Map]);
  });

  test("does nothing without a window", () => {
    const noWindow: Record<string, unknown> = {};
    installDomGlobals(noWindow);

    expect(noWindow.document).toBeUndefined();
  });
});
