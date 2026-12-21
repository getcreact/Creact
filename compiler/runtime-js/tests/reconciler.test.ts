import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {act, createElement, useState} from "react";

import {invalidateStyleCache} from "../src/reconciler/style/invalidation.js";
import {clearHostGlobals, hostGlobals} from "./support/globals.js";
import {JsonEngineMock} from "./support/json-engine.js";
import {mount} from "./support/render.js";

let engine: JsonEngineMock;

const TABLE = {
  "btn-primary": {backgroundColor: "#3b82f6", paddingX: 12},
  x: {color: "red"},
};

beforeEach(() => {
  engine = new JsonEngineMock();
  hostGlobals.__cr_engine = engine;
  hostGlobals.__cr_styles = TABLE;
  invalidateStyleCache();
});

afterEach(() => {
  clearHostGlobals("__cr_engine", "__cr_styles");
});

function createdJson(type: string): string {
  const handle = engine.handleFor(type);
  const call = engine.callsOf("createPrimitive").find((c) => c.args[2] === handle);
  if (!call) throw new Error(`no createPrimitive for ${type}`);

  return call.args[1] as string;
}

function keyPosition(json: string, key: string): number {
  return json.indexOf(`"${key}"`);
}

describe("reconciler host config", () => {
  test("a className is resolved into style props and not sent itself", async () => {
    const root = await mount(createElement("box", {className: "x"}));

    expect(engine.lastCreatedProps("box").color).toBe("red");
    expect(engine.lastCreatedProps("box").className).toBeUndefined();
    act(() => root.unmount());
  });

  test("setRoot is called exactly once for the root container", async () => {
    const root = await mount(createElement("box", {}));

    expect(engine.callsOf("setRoot")).toHaveLength(1);
    act(() => root.unmount());
  });

  test("a mounted child is created and appended to its parent", async () => {
    const root = await mount(createElement("box", {className: "btn-primary"}, createElement("text", {key: "a"}, "hi")));

    const box = engine.handleFor("box");
    const text = engine.handleFor("text");
    expect(engine.callsOf("appendChild").map((c) => c.args)).toContainEqual([box, text]);
    act(() => root.unmount());
  });

  test("commitUpdate sends only the changed prop", async () => {
    let setLabel: (label: string) => void = () => {};

    function App() {
      const [label, set] = useState("hi");
      setLabel = set;

      return createElement("box", {dataLabel: label});
    }

    const root = await mount(createElement(App));
    await act(async () => {
      setLabel("yo");
    });

    expect(engine.lastPropsSentTo(engine.handleFor("box"))).toEqual({dataLabel: "yo"});
    act(() => root.unmount());
  });

  test("shorthand style keys serialize before their longhands", async () => {
    const style = {
      borderBottomLeftRadius: 0,
      borderTopLeftRadius: 12,
      borderRadius: 8,
      columnGap: 16,
      gap: 4,
      paddingTop: 9,
      paddingY: 5,
      padding: 2,
    };
    const root = await mount(createElement("box", {style}));

    const json = createdJson("box");
    expect(keyPosition(json, "borderRadius")).toBeLessThan(keyPosition(json, "borderBottomLeftRadius"));
    expect(keyPosition(json, "borderRadius")).toBeLessThan(keyPosition(json, "borderTopLeftRadius"));
    expect(keyPosition(json, "gap")).toBeLessThan(keyPosition(json, "columnGap"));
    expect(keyPosition(json, "padding")).toBeLessThan(keyPosition(json, "paddingY"));
    expect(keyPosition(json, "paddingY")).toBeLessThan(keyPosition(json, "paddingTop"));
    act(() => root.unmount());
  });

  test("createPrimitive props are sent in key order", async () => {
    const root = await mount(createElement("box", {color: "red", width: 10, opacity: 0.5}));

    const json = createdJson("box");
    expect(keyPosition(json, "color")).toBeLessThan(keyPosition(json, "opacity"));
    expect(keyPosition(json, "opacity")).toBeLessThan(keyPosition(json, "width"));
    act(() => root.unmount());
  });

  test("removing a child detaches and destroys its node", async () => {
    let setShow: (show: boolean) => void = () => {};

    function App() {
      const [show, set] = useState(true);
      setShow = set;

      return createElement("box", {}, show ? createElement("text", {key: "t"}, "yo") : null);
    }

    const root = await mount(createElement(App));
    const box = engine.handleFor("box");
    const text = engine.handleFor("text");
    await act(async () => {
      setShow(false);
    });

    expect(engine.callsOf("removeChild").map((c) => c.args)).toContainEqual([box, text]);
    expect(engine.liveHandles().has(text)).toBe(false);
    act(() => root.unmount());
  });

  test("event handlers are not serialized into the props", async () => {
    const root = await mount(createElement("box", {onClick: () => {}, className: "x"}));

    expect(engine.lastCreatedProps("box").onClick).toBeUndefined();
    expect(engine.lastCreatedProps("box").color).toBe("red");
    act(() => root.unmount());
  });

  test("an image's asset and inline mixBlendMode reach the native node", async () => {
    const root = await mount(createElement("image", {asset: "logo.gif", style: {mixBlendMode: "screen", width: 64}}));

    expect(engine.lastCreatedProps("image")).toMatchObject({asset: "logo.gif", mixBlendMode: "screen"});
    act(() => root.unmount());
  });

  test("a circular inline style still creates the node with its plain values", async () => {
    const style: Record<string, unknown> = {color: "red"};
    style.self = style;
    const root = await mount(createElement("box", {style}));

    expect(engine.lastCreatedProps("box").color).toBe("red");
    act(() => root.unmount());
  });
});
