import {describe, expect, test} from "bun:test";

import {type CrBundleRun, missingFeatureError, runFixture, runSource} from "./support/feature-run";

const HANDLER_PROP_TABLE = "TYPE_BY_PROP";

function quietAtTheEnd(run: CrBundleRun): string[] {
  return (run.quiet[run.quiet.length - 1] ?? "").split(" ");
}

describe("the handler props that wake a quiet event", () => {
  test("an app without handlers ships no table of them and keeps wheel quiet", async () => {
    const run = await runFixture("plain");

    expect(run.code).not.toContain(HANDLER_PROP_TABLE);
    expect(quietAtTheEnd(run)).toContain("wheel");
  }, 60_000);

  test("an onWheel prop tells the host to send wheel events", async () => {
    const run = await runSource(`root.render(<div onWheel={() => {}} />);`);

    expect(run.code).toContain(HANDLER_PROP_TABLE);
    expect(quietAtTheEnd(run)).not.toContain("wheel");
    expect(quietAtTheEnd(run)).toContain("animationend");
  }, 60_000);

  test("a handler prop the scan could not see is reported and wakes nothing", async () => {
    const run = await runSource(`const prop = ["o", "nWheel"].join("");
root.render(<div {...{[prop]: () => {}}} />);`);

    expect(run.code).not.toContain(HANDLER_PROP_TABLE);
    expect(quietAtTheEnd(run)).toContain("wheel");
    expect(run.errors).toEqual([missingFeatureError("an event handler prop", "handlers")]);
  }, 60_000);
});
