/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {TOOLTIP_DELAY_MS} from "../src/reconciler/elements/tooltip.js";
import {tooltipPosition} from "../src/reconciler/elements/tooltip-position.js";
import {noteViewportChanged} from "../src/reconciler/style/viewport.js";
import {handleOf} from "./support/elements.js";
import {hostGlobals} from "./support/globals.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {advance, enter, installTooltipClockPerTest, runFrame, shownTooltip, tooltipOrNull} from "./support/tooltip-clock.js";

installJsonHostPerTest();
installTooltipClockPerTest();

async function hoverTitled(title: string, x?: number, y?: number) {
  const root = await mount(<box testID="btn" title={title} />);
  enter(handleOf("testID", "btn"), x, y);
  advance(TOOLTIP_DELAY_MS);

  return () => act(() => root.unmount());
}

describe("tooltips and the viewport", () => {
  test("touch-first devices get no tooltips", async () => {
    hostGlobals.__cr_viewport = {width: 400, height: 800, pointer: "coarse"};
    noteViewportChanged();
    const unmount = await hoverTitled("Save");

    expect(tooltipOrNull()).toBeNull();
    unmount();
  });

  test("dark schemes get the dark look", async () => {
    hostGlobals.__cr_viewport = {width: 800, height: 600, colorScheme: "dark"};
    noteViewportChanged();
    const unmount = await hoverTitled("Save");

    expect(shownTooltip().props).toMatchObject({"data-cr-scheme": "dark", backgroundColor: "#2b2b2b"});
    unmount();
  });
});

describe("tooltip measuring", () => {
  function simulateSmallScreen(): void {
    hostGlobals.__cr_viewport = {width: 200, height: 100};
    hostGlobals.__cr_native = {setFocus: () => {}, getNodeRect: () => ({x: 0, y: 0, w: 100, h: 20})};
    noteViewportChanged();
  }

  test("stays invisible until it is measured after layout", async () => {
    simulateSmallScreen();
    const unmount = await hoverTitled("A long title", 150, 90);

    expect(shownTooltip().props.opacity).toBe(0);
    unmount();
  });

  test("once measured it shows, moved to stay on screen", async () => {
    simulateSmallScreen();
    const unmount = await hoverTitled("A long title", 150, 90);

    runFrame();

    expect(shownTooltip().props).toMatchObject({opacity: 1, left: 96, top: 66});
    unmount();
  });
});

describe("tooltipPosition", () => {
  test.each([
    ["below-right of the pointer by default", 10, 10, 800, 600, {left: 20, top: 28}],
    ["clamped at the right edge", 790, 10, 800, 600, {left: 746, top: 28}],
    ["flipped above the pointer at the bottom edge", 10, 590, 800, 600, {left: 20, top: 566}],
    ["below-right in a zero-sized viewport", 0, 0, 0, 0, {left: 10, top: 18}],
  ])("places a 50x20 tooltip %s", (_, x, y, viewportWidth, viewportHeight, expected) => {
    expect(tooltipPosition(x, y, 50, 20, viewportWidth, viewportHeight)).toEqual(expected);
  });
});
