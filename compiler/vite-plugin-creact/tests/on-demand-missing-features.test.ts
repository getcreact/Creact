import {describe, expect, test} from "bun:test";

import {installedFeatures, missingFeatureError, runFixture} from "./support/feature-run";

function reportedFeature(line: string): string | undefined {
  return /"([a-z]+)" feature/.exec(line)?.[1];
}

describe("a feature that only shows up at run time", () => {
  test("is left out and the app still mounts", async () => {
    const {code, probe} = await runFixture("runtime-names");

    expect(installedFeatures(code)).toEqual([]);
    expect(probe).toEqual({mounted: true});
  }, 60_000);

  test("is reported once per feature, naming the option that forces it", async () => {
    const {errors} = await runFixture("runtime-names");

    expect(errors.map(reportedFeature).sort()).toEqual(["dialog", "dom", "handlers"]);
    expect(errors).toContain(missingFeatureError("<dialog>", "dialog"));
  }, 60_000);

  test("features.include bundles it and the report is gone", async () => {
    const {code, errors} = await runFixture("runtime-names", {include: ["dialog", "handlers", "dom"]});

    expect(installedFeatures(code)).toEqual(["dialog", "dom", "handlers"]);
    expect(errors).toEqual([]);
  }, 60_000);

  test("features.exclude drops a feature the scan would keep, and its use is reported", async () => {
    const {code, errors} = await runFixture("checkbox", {exclude: ["controls"]});

    expect(installedFeatures(code)).toEqual(["forms", "handlers"]);
    expect(errors).toEqual([missingFeatureError("<input>", "controls")]);
  }, 60_000);
});
