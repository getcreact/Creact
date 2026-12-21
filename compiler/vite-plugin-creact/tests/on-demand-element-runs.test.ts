import {describe, expect, test} from "bun:test";

import {esbuildBundle} from "./support/app-bundle";
import {type CrBundleRun, installedFeatures, runFixture} from "./support/feature-run";
import {APP_PREAMBLE} from "./support/on-demand-build";

const TOP_LAYER_PROP = "__crTopLayer";

function topLayerOrders(run: CrBundleRun): unknown[] {
  return [...run.created, ...run.updated].map((node) => node.props[TOP_LAYER_PROP]).filter((order) => order !== undefined);
}

describe("bundles run with exactly the features they use", () => {
  test("an app without refs or HTML controls renders without the DOM layer", async () => {
    const {code, probe} = await runFixture("plain");

    expect(installedFeatures(code)).toEqual([]);
    expect(probe).toEqual({count: 2});
  }, 60_000);

  test("an app that imports react-dom before creact starts up", async () => {
    const {code, probe, created} = await runFixture("portal");

    expect(installedFeatures(code)).toEqual([]);
    expect(probe).toEqual({mounted: true});
    expect(created.map((node) => node.type)).toContain("text");
  }, 60_000);

  test("a click reaches its handler", async () => {
    const {code, probe} = await runFixture("click");

    expect(installedFeatures(code)).toEqual(["handlers"]);
    expect(probe).toEqual({clicks: 1});
  }, 60_000);

  test("a ref gets a DOM element", async () => {
    const {code, probe} = await runFixture("refs");

    expect(installedFeatures(code)).toEqual(["dom", "handlers"]);
    expect(probe).toEqual({tagName: "DIV", width: 0});
  }, 60_000);

  test("a checkbox gets its control parts and styles", async () => {
    const {code, probe, created} = await runFixture("checkbox");

    expect(installedFeatures(code)).toEqual(["controls", "forms", "handlers"]);
    expect(probe).toEqual({mounted: true});
    expect(created.map((node) => node.props.width)).toEqual(["100%", 13, 4]);
  }, 60_000);
});

describe("the top layer", () => {
  test("is left out of an app without a dialog, select, tooltip or portal", async () => {
    const run = await runFixture("plain");

    expect(run.code).not.toContain(TOP_LAYER_PROP);
    expect(topLayerOrders(run)).toEqual([]);
  }, 60_000);

  test("is installed by the first portal that renders into it", async () => {
    const run = await runFixture("portal");

    expect(run.code).toContain(TOP_LAYER_PROP);
    expect(topLayerOrders(run)).toEqual([1]);
  }, 60_000);

  test("comes with a feature that opens into it", async () => {
    const code = await esbuildBundle(`${APP_PREAMBLE}root.render({type: "box", props: {title: "More"}});\n`);

    expect(code).toContain(TOP_LAYER_PROP);
  }, 30_000);
});
