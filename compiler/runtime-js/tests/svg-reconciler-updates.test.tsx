import {describe, expect, test} from "bun:test";
import {act, type ReactNode, useState} from "react";

import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {markupSends, SVG_NAMESPACE, svgMarkup, svgProps} from "./support/svg-host.js";

installJsonHostPerTest();

describe("svg markup updates", () => {
  let setOffset: (offset: number) => void = () => {};

  function Dash(): ReactNode {
    const [offset, set] = useState(100);
    setOffset = set;

    return (
      <svg viewBox="0 0 100 10">
        <path d="M0 5H100" stroke="#fff" style={{strokeDasharray: "100 200", strokeDashoffset: offset}} />
      </svg>
    );
  }

  test("the first commit sends the markup once", async () => {
    const root = await mount(<Dash />);

    expect(markupSends()).toBe(1);
    expect(String(svgMarkup())).toContain('stroke-dashoffset="100"');
    act(() => root.unmount());
  });

  test("state-driven style on a vector child re-sends only the markup", async () => {
    const root = await mount(<Dash />);

    await act(async () => setOffset(37.5));

    expect(markupSends()).toBe(2);
    expect(engine.lastPropsSentTo(engine.handleFor("svg"))).toEqual({markup: expect.stringContaining('stroke-dashoffset="37.5"')});
    act(() => root.unmount());
  });

  test("setting the same style value again sends nothing", async () => {
    const root = await mount(<Dash />);
    await act(async () => setOffset(37.5));

    await act(async () => setOffset(37.5));

    expect(markupSends()).toBe(2);
    act(() => root.unmount());
  });

  test("a re-render with an unchanged tree sends no markup", async () => {
    let bump: () => void = () => {};
    function Icon(): ReactNode {
      const [count, set] = useState(0);
      bump = () => set(count + 1);

      return (
        <svg viewBox="0 0 1 1" data-n={count}>
          <rect width={1} height={1} fill="#123456" />
        </svg>
      );
    }
    const root = await mount(<Icon />);
    const before = markupSends();

    await act(async () => bump());

    expect(markupSends()).toBe(before);
    act(() => root.unmount());
  });
});

describe("svg children and attributes", () => {
  let setItems: (items: string[]) => void = () => {};

  function List(): ReactNode {
    const [items, set] = useState(["a", "b"]);
    setItems = set;

    return (
      <svg>
        {items.map((id) => (
          <g key={id} id={id} />
        ))}
      </svg>
    );
  }

  test.each([
    ["adding and reordering", ["b", "c", "a"], '<g id="b"/><g id="c"/><g id="a"/>'],
    ["removing all", [], ""],
  ])("%s vector children updates the markup", async (_, items, children) => {
    const root = await mount(<List />);
    expect(svgMarkup()).toBe(`<svg ${SVG_NAMESPACE}><g id="a"/><g id="b"/></svg>`);

    await act(async () => setItems(items));

    expect(svgMarkup()).toBe(`<svg ${SVG_NAMESPACE}>${children}</svg>`);
    act(() => root.unmount());
  });

  test("a root attribute change re-serializes and is not sent as a prop", async () => {
    let setViewBox: (viewBox: string) => void = () => {};
    function Scaled(): ReactNode {
      const [viewBox, set] = useState("0 0 10 10");
      setViewBox = set;

      return <svg viewBox={viewBox} style={{width: 10}} />;
    }
    const root = await mount(<Scaled />);

    await act(async () => setViewBox("0 0 20 10"));

    expect(svgMarkup()).toBe(`<svg ${SVG_NAMESPACE} viewBox="0 0 20 10"></svg>`);
    expect(svgProps().viewBox).toBeUndefined();
    act(() => root.unmount());
  });

  test("title text is kept, escaped and updated", async () => {
    let setLabel: (label: string) => void = () => {};
    function Titled(): ReactNode {
      const [label, set] = useState("one");
      setLabel = set;

      return (
        <svg>
          <title>{label} &amp; more</title>
        </svg>
      );
    }
    const root = await mount(<Titled />);
    expect(svgMarkup()).toBe(`<svg ${SVG_NAMESPACE}><title>one &amp; more</title></svg>`);

    await act(async () => setLabel("two"));

    expect(svgMarkup()).toBe(`<svg ${SVG_NAMESPACE}><title>two &amp; more</title></svg>`);
    act(() => root.unmount());
  });
});
