import {afterEach, beforeEach, describe, expect, spyOn, test} from "bun:test";
import * as React from "react";
import {createElement} from "react";

import {HANDLED_EVENT_PROPS, isHandledEventProp} from "../src/reconciler/handler-table.js";
import {devOverlayEnabled, withDevOverlay} from "../src/reconciler/style/dev-overlay.js";
import {devWarnings, subscribeDevWarnings} from "../src/reconciler/style/dev-warnings.js";
import {checkElementProps, resetDevWarnings} from "../src/reconciler/style/diagnostics.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

let warnSpy: ReturnType<typeof spyOn>;

beforeEach(() => {
  resetDevWarnings();
  warnSpy = spyOn(console, "warn").mockImplementation(() => {});
});

afterEach(() => {
  warnSpy.mockRestore();
});

const messages = () => devWarnings().map((w) => w.message);

describe("inline style warnings", () => {
  async function mountTwoCellsWithFloat(): Promise<void> {
    const style = {width: 10, float: "left"};
    await mount(createElement("box", {className: "row"}, createElement("box", {className: "cell", style}), createElement("box", {className: "cell", style: {...style}})));
  }

  test("an unknown key is reported once, naming the element", async () => {
    await mountTwoCellsWithFloat();

    expect(messages()).toEqual(['style.float on <box className="cell"> is not supported by creact and is ignored']);
  });

  test("a repeated unknown key logs one console warning", async () => {
    await mountTwoCellsWithFloat();

    expect(warnSpy).toHaveBeenCalledTimes(1);
  });

  test("a warning names the owning component from the owner stack", async () => {
    const capture = spyOn(React, "captureOwnerStack").mockReturnValue("\n    at box (<anonymous>)\n    at Panel (panel.tsx:1:1)");
    await mount(createElement("box", {style: {float: "left"}}));

    expect(messages()).toEqual(["style.float on <box> in <Panel> is not supported by creact and is ignored"]);
    capture.mockRestore();
  });

  test("elements with nothing to report never capture an owner stack", async () => {
    const capture = spyOn(React, "captureOwnerStack");
    function Panel() {
      return createElement("box", {className: "row", style: {width: 10}});
    }
    function App() {
      return createElement(Panel);
    }
    await mount(createElement(App));

    expect(messages()).toEqual([]);
    expect(capture).not.toHaveBeenCalled();
    capture.mockRestore();
  });

  test("a value the runtime can't parse is reported", () => {
    checkElementProps("box", {style: {transform: "perspective(500px)", width: "calc(1px +)"}});
    expect(messages()).toContainEqual(expect.stringContaining('style.transform: "perspective(500px)"'));
  });

  test("objects as values are reported, custom properties and supported keys are not", () => {
    checkElementProps("box", {style: {width: {px: 1}, "--accent": "#fff", height: "50%", opacity: 0.5}});
    expect(messages()).toEqual(["style.width on <box> has a object value, which is ignored (use a string or number)"]);
  });

  test("shorthands are checked by their longhands", () => {
    checkElementProps("box", {style: {padding: "1px 2px", margin: "4px"}});
    expect(messages()).toEqual([]);
  });
});

describe("event handler and prop warnings", () => {
  test("a handler creact never calls is reported, known ones and their capture form are not", async () => {
    const noop = () => {};
    await mount(
      createElement("box", {
        onClick: noop,
        onClickCapture: noop,
        onKeyDown: noop,
        onDrag: noop,
        onDoubleClick: noop,
      }),
    );
    expect(messages()).toEqual(["onDrag on <box> is never called: creact does not dispatch this event"]);
  });

  test("the handler table lists onTransitionEnd", () => {
    expect(HANDLED_EVENT_PROPS.has("onTransitionEnd")).toBe(true);
  });

  test.each([
    ["onPointerDownCapture", true],
    ["onTouchStart", false],
  ])("isHandledEventProp(%s) is %p", (name, handled) => {
    expect(isHandledEventProp(name)).toBe(handled);
  });

  test("title on a box is not reported: it shows as a tooltip", async () => {
    await mount(createElement("box", {title: "Save"}));
    expect(messages()).toEqual([]);
  });

  test("nothing is reported outside development builds", async () => {
    const testEnv = process.env.NODE_ENV;
    process.env.NODE_ENV = "production";
    try {
      await mount(createElement("box", {title: "Save", onDrag: () => {}, style: {float: "left"}}));
    } finally {
      process.env.NODE_ENV = testEnv;
    }
    expect(devWarnings()).toEqual([]);
  });
});

describe("dev overlay", () => {
  test("subscribers hear about new warnings", () => {
    let calls = 0;
    const off = subscribeDevWarnings(() => calls++);
    checkElementProps("box", {style: {float: "left"}});
    off();
    checkElementProps("box", {style: {clear: "both"}});
    expect(calls).toBe(1);
  });

  test("is off under the test runner", () => {
    expect(devOverlayEnabled()).toBe(false);
  });

  test("leaves the tree unchanged while off", () => {
    const element = createElement("box");

    expect(withDevOverlay(element)).toBe(element);
  });

  test("can be turned off with a global", () => {
    (globalThis as {__creactDevOverlay?: boolean}).__creactDevOverlay = false;
    try {
      expect(devOverlayEnabled()).toBe(false);
    } finally {
      delete (globalThis as {__creactDevOverlay?: boolean}).__creactDevOverlay;
    }
  });
});
