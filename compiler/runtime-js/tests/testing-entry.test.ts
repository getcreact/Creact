import {describe, expect, test} from "bun:test";
import path from "node:path";

const TESTING_APP = path.join(import.meta.dir, "fixtures", "testing-app");

describe("the creact/testing entry", () => {
  test("lets an app test its components from the public package", () => {
    const run = Bun.spawnSync([process.execPath, "test", "./cart.check.tsx"], {cwd: TESTING_APP});

    expect(run.exitCode, run.stderr.toString()).toBe(0);
  }, 30_000);
});
