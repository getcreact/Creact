/** @jsxImportSource ../src */
import {describe, expect, test} from "bun:test";
import {act} from "react";

import {hostProps, nodeByTag} from "./support/elements.js";
import {installJsonHostPerTest} from "./support/json-host.js";
import {mount} from "./support/render.js";

installJsonHostPerTest();

describe("progress and meter", () => {
  test("a progress bar fills to its value", async () => {
    const root = await mount(<progress value={0.25} />);

    expect(JSON.stringify(hostProps(nodeByTag("cr-progress-value").hostHandle))).toContain("25.000%");
    act(() => root.unmount());
  });

  test("a meter above high when optimum is low reports the bad region", async () => {
    const root = await mount(<meter min={0} max={10} value={9} low={3} high={8} optimum={1} />);

    expect(hostProps(nodeByTag("cr-meter-value").hostHandle)["data-region"]).toBe("bad");
    act(() => root.unmount());
  });
});
