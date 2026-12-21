/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {TOOLTIP_DELAY_MS} from "../src/reconciler/elements/tooltip.js";
import {handleOf, send} from "./support/elements.js";
import {engine, installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";
import {advance, enter, installTooltipClockPerTest, leave, shownTooltip, tooltipOrNull} from "./support/tooltip-clock.js";

installJsonHostPerTest();
installTooltipClockPerTest();

async function mountTitled(title = "Save") {
  const root = await mount(<box testID="btn" title={title} />);

  return {button: handleOf("testID", "btn"), unmount: () => act(() => root.unmount())};
}

describe("title tooltip timing", () => {
  test("does not show before the hover delay", async () => {
    const {button, unmount} = await mountTitled();
    enter(button);

    advance(TOOLTIP_DELAY_MS - 1);

    expect(tooltipOrNull()).toBeNull();
    unmount();
  });

  test("shows the title after the hover delay", async () => {
    const {button, unmount} = await mountTitled("Save the file");
    enter(button);

    advance(TOOLTIP_DELAY_MS);

    expect(shownTooltip().text).toBe("Save the file");
    unmount();
  });

  test("shows below-right of the pointer, in the top layer", async () => {
    const {button, unmount} = await mountTitled();
    enter(button, 50, 40);

    advance(TOOLTIP_DELAY_MS);

    expect(shownTooltip().props.__crTopLayer).toBeGreaterThan(0);
    expect(shownTooltip().props).toMatchObject({left: 60, top: 58});
    unmount();
  });

  test("moving restarts the delay and the tooltip follows the last position", async () => {
    const {button, unmount} = await mountTitled();
    enter(button);
    advance(300);
    send(button, {type: "pointerMove", x: 52, y: 41});

    advance(300);
    expect(tooltipOrNull()).toBeNull();
    advance(200);

    expect(shownTooltip().props.left).toBe(62);
    unmount();
  });

  test("leaving before the delay cancels it", async () => {
    const {button, unmount} = await mountTitled();
    enter(button);
    advance(100);

    leave(button);
    advance(1000);

    expect(tooltipOrNull()).toBeNull();
    unmount();
  });

  test("leaving hides a shown tooltip and destroys its node", async () => {
    const {button, unmount} = await mountTitled();
    enter(button);
    advance(TOOLTIP_DELAY_MS);
    const {handle} = shownTooltip();

    leave(button);

    expect(tooltipOrNull()).toBeNull();
    expect(engine.liveHandles().has(handle)).toBe(false);
    unmount();
  });
});
