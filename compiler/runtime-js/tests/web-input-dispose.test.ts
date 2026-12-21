import {describe, expect, test} from "bun:test";

import createWebHost from "../src/web/host/host.js";
import type {StubElement} from "./support/stub-element.js";
import {installStubWindowPerTest, makeHarness} from "./support/web-input-harness.js";

installStubWindowPerTest();

const WINDOW_EVENTS = ["keydown", "keyup", "mouseup"];
const STAGE_EVENTS = [
  "mousemove",
  "mousedown",
  "mouseup",
  "mouseleave",
  "beforeinput",
  "scroll",
  "compositionstart",
  "compositionupdate",
  "compositionend",
  "pointerdown",
  "pointercancel",
  "wheel",
  "focusin",
  "input",
  "copy",
  "cut",
  "paste",
];
const DOCUMENT_EVENTS = ["mousedown", "contextmenu", "selectionchange"];

describe("web host input dispose", () => {
  test("WebInput listens on the window, the stage and the document", async () => {
    const h = await makeHarness();

    expect(h.win.listeners.get("keydown")?.length).toBe(1);
    expect(h.stage.count("mousemove")).toBe(1);
    expect(h.win.doc.count("mousedown")).toBe(1);
  });

  test("dispose removes every listener WebInput installed", async () => {
    const h = await makeHarness();

    h.input.dispose();

    expect(WINDOW_EVENTS.filter((type) => (h.win.listeners.get(type)?.length ?? 0) > 0)).toEqual([]);
    expect(STAGE_EVENTS.filter((type) => h.stage.count(type) > 0)).toEqual([]);
    expect(DOCUMENT_EVENTS.filter((type) => h.win.doc.count(type) > 0)).toEqual([]);
  });

  test("a disposed input sends no events", async () => {
    const h = await makeHarness();
    const panel = h.create("box", {});
    h.input.dispose();
    h.events.length = 0;

    h.mousedown(panel);
    h.keydown({key: "a", code: "KeyA"});

    expect(h.events).toEqual([]);
  });

  test("createWebHost disposes its input", async () => {
    const h = await makeHarness();
    const host = await createWebHost({width: 320, height: 200, mount: h.win.doc.body, stylesUrl: null, varsUrl: null, mqUrl: null, keyframesUrl: null});
    const hostStage = host.stage as unknown as StubElement;
    expect(hostStage.count("mousemove")).toBe(1);

    host.dispose();

    expect(["mousemove", "mousedown", "scroll"].filter((type) => hostStage.count(type) > 0)).toEqual([]);
  });
});
