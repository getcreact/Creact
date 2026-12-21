/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act, useState} from "react";

import {TOOLTIP_DELAY_MS} from "../src/reconciler/elements/tooltip.js";
import {handleOf, send} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {advance, enter, installTooltipClockPerTest, leave, shownTooltip, tooltipOrNull} from "./support/tooltip-clock.js";

installJsonHostPerTest();
installTooltipClockPerTest();

function hoverUntilShown(handle: number): void {
  enter(handle);
  advance(TOOLTIP_DELAY_MS);
}

describe("title tooltips across re-renders", () => {
  let setLabel: (next: [string, string]) => void = () => {};

  function Owner() {
    const [[title, className], set] = useState<[string, string]>(["Save", "a"]);
    setLabel = set;

    return <box testID="btn" title={title} className={className} />;
  }

  test("a re-render that keeps the title keeps the same tooltip", async () => {
    const root = await mount(<Owner />);
    hoverUntilShown(handleOf("testID", "btn"));
    const {handle} = shownTooltip();

    act(() => setLabel(["Save", "b"]));

    expect(tooltipOrNull()?.handle).toBe(handle);
    act(() => root.unmount());
  });

  test("a changed title drops the old tooltip", async () => {
    const root = await mount(<Owner />);
    hoverUntilShown(handleOf("testID", "btn"));

    act(() => setLabel(["Open", "b"]));

    expect(tooltipOrNull()?.text).not.toBe("Save");
    act(() => root.unmount());
  });

  test("unmounting the element removes its tooltip", async () => {
    let setShown: (on: boolean) => void = () => {};
    function App() {
      const [on, set] = useState(true);
      setShown = set;

      return on ? <box testID="btn" title="Save" /> : null;
    }
    const root = await mount(<App />);
    hoverUntilShown(handleOf("testID", "btn"));

    await act(async () => setShown(false));

    expect(tooltipOrNull()).toBeNull();
    act(() => root.unmount());
  });
});

describe("title tooltips and input", () => {
  test("a press hides it and it stays hidden while the pointer is over", async () => {
    const root = await mount(<box testID="btn" title="Save" />);
    const button = handleOf("testID", "btn");
    hoverUntilShown(button);

    send(button, {type: "pointerDown", x: 50, y: 40, button: 0});
    expect(tooltipOrNull()).toBeNull();
    advance(2000);

    expect(tooltipOrNull()).toBeNull();
    act(() => root.unmount());
  });

  test("after a press it shows again once the pointer re-enters", async () => {
    const root = await mount(<box testID="btn" title="Save" />);
    const button = handleOf("testID", "btn");
    hoverUntilShown(button);
    send(button, {type: "pointerDown", x: 50, y: 40, button: 0});

    leave(button);
    hoverUntilShown(button);

    expect(tooltipOrNull()).not.toBeNull();
    act(() => root.unmount());
  });

  test("a key press hides it", async () => {
    const root = await mount(<box testID="btn" title="Save" />);
    const button = handleOf("testID", "btn");
    hoverUntilShown(button);

    send(button, {type: "keyDown", key: "a"});

    expect(tooltipOrNull()).toBeNull();
    act(() => root.unmount());
  });
});

describe("nested titles", () => {
  const nested = (
    <box testID="outer" title="Outer">
      <box testID="inner" title="Inner" />
      <box testID="quiet" title="" />
    </box>
  );

  test("the innermost title wins", async () => {
    const root = await mount(nested);
    enter(handleOf("testID", "outer"));

    hoverUntilShown(handleOf("testID", "inner"));

    expect(shownTooltip().text).toBe("Inner");
    act(() => root.unmount());
  });

  test("leaving the inner element hides it, then the outer title shows after the delay", async () => {
    const root = await mount(nested);
    enter(handleOf("testID", "outer"));
    hoverUntilShown(handleOf("testID", "inner"));

    leave(handleOf("testID", "inner"));
    expect(tooltipOrNull()).toBeNull();
    advance(TOOLTIP_DELAY_MS);

    expect(shownTooltip().text).toBe("Outer");
    act(() => root.unmount());
  });

  test("title='' turns an inherited title off", async () => {
    const root = await mount(nested);
    enter(handleOf("testID", "outer"));

    hoverUntilShown(handleOf("testID", "quiet"));

    expect(tooltipOrNull()).toBeNull();
    act(() => root.unmount());
  });
});
