import {describe, expect, test} from "bun:test";
import {act, createElement, type ReactNode, useState} from "react";

import {flushCommands} from "../src/reconciler/host-ops.js";
import {STATIC_KEY_IDS} from "../src/reconciler/wire/interned-table.js";
import {OP_SET_PROPS, TAG_UTF8} from "../src/reconciler/wire/opcodes.js";
import {hostTree} from "./support/elements.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {installRingEngine} from "./support/ring-engine-install.js";
import {commandsWithOp, RingEngineMock} from "./support/ring.js";
import {entriesOf} from "./support/ring-decoder.js";
import {SVG_NAMESPACE, svgMarkup, svgProps} from "./support/svg-host.js";
import {pendingSvgCount} from "../src/reconciler/svg/vector-host.js";

installJsonHostPerTest();

describe("svg reconciles into one native primitive", () => {
  const icon = (
    <svg viewBox="0 0 10 10" fill="none" style={{width: 20}}>
      <g>
        <path d="M0 0L10 10" stroke="red" strokeWidth={2} />
        <circle cx={5} cy={5} r={1} />
      </g>
    </svg>
  );

  test("vector children never become native nodes", async () => {
    const root = await mount(icon);

    expect(engine.created.map((c) => c.type)).toEqual(["box", "svg"]);
    act(() => root.unmount());
  });

  test("the children are serialized into the svg's markup", async () => {
    const root = await mount(icon);

    expect(svgMarkup()).toBe(`<svg ${SVG_NAMESPACE} viewBox="0 0 10 10" fill="none"><g><path d="M0 0L10 10" stroke="red" stroke-width="2"/><circle cx="5" cy="5" r="1"/></g></svg>`);
    act(() => root.unmount());
  });

  test("layout style stays a native prop while svg attributes stay in the markup", async () => {
    const root = await mount(icon);

    expect(svgProps().width).toBe(20);
    expect(svgProps().viewBox).toBeUndefined();
    expect(svgProps().fill).toBeUndefined();
    act(() => root.unmount());
  });

  test("an svg inside a box is appended to it like any primitive", async () => {
    const root = await mount(
      createElement(
        "box",
        {className: "row"},
        <svg viewBox="0 0 1 1">
          <rect width={1} height={1} />
        </svg>,
      ),
    );

    const svg = engine.handleFor("svg");
    expect(hostTree().get(engine.handleFor("box"))?.children).toEqual([svg]);
    expect(hostTree().get(svg)?.children).toEqual([]);
    act(() => root.unmount());
  });
});

describe("svg refs", () => {
  async function mountWithRefs() {
    const seen: {svg: unknown; path: unknown} = {svg: undefined, path: undefined};
    const root = await mount(
      <svg
        ref={(handle) => {
          seen.svg = handle;
        }}
      >
        <path
          ref={(handle) => {
            seen.path = handle;
          }}
          d="M0 0"
        />
      </svg>,
    );

    return {seen, unmount: () => act(() => root.unmount())};
  }

  test("the svg gets an svg element over its native handle", async () => {
    const {seen, unmount} = await mountWithRefs();

    expect((seen.svg as {tagName?: string}).tagName).toBe("svg");
    expect(Number(seen.svg)).toBe(engine.handleFor("svg"));
    unmount();
  });

  test("a vector child's ref gets null", async () => {
    const {seen, unmount} = await mountWithRefs();

    expect(seen.path).toBeNull();
    unmount();
  });
});

describe("svg edge cases", () => {
  test("a vector tag outside an svg renders nothing and warns once", async () => {
    const warnings: unknown[] = [];
    const warn = console.warn;
    console.warn = (...args: unknown[]) => warnings.push(args[0]);
    try {
      const root = await mount(createElement("box", null, <path d="M0 0" />, <path d="M1 1" />));
      act(() => root.unmount());
    } finally {
      console.warn = warn;
    }

    expect(engine.created.map((c) => c.type)).toEqual(["box", "box"]);
    expect(warnings.filter((w) => String(w).includes("<path>"))).toHaveLength(1);
  });

  test("unmounting an svg destroys its primitive and leaves nothing pending", async () => {
    let show: (visible: boolean) => void = () => {};
    function Toggle(): ReactNode {
      const [visible, set] = useState(true);
      show = set;

      return visible ? (
        <svg>
          <path d="M0 0" />
        </svg>
      ) : null;
    }
    const root = await mount(<Toggle />);
    const svg = engine.handleFor("svg");

    await act(async () => show(false));

    expect(engine.liveHandles().has(svg)).toBe(false);
    expect(pendingSvgCount()).toBe(0);
    act(() => root.unmount());
  });
});

describe("svg markup over the command ring", () => {
  test("markup crosses as one UTF-8 entry under its static key", async () => {
    const ring = new RingEngineMock();
    const uninstall = installRingEngine(ring);
    const root = await mount(
      <svg viewBox="0 0 2 2">
        <rect width={1} height={1} fill="#fff" />
      </svg>,
    );
    flushCommands();

    const markupKey = STATIC_KEY_IDS.get("markup");
    const entries = commandsWithOp(ring, OP_SET_PROPS)
      .flatMap(entriesOf)
      .filter((entry) => entry.keyId === markupKey);
    act(() => root.unmount());
    flushCommands();
    uninstall();

    expect(markupKey).not.toBeUndefined();
    expect(entries).toMatchObject([{tag: TAG_UTF8, value: `<svg ${SVG_NAMESPACE} viewBox="0 0 2 2"><rect width="1" height="1" fill="#fff"/></svg>`}]);
  });
});
