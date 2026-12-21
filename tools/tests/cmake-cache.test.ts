import {afterAll, beforeAll, describe, expect, test} from "bun:test";
import {mkdtempSync, rmSync, writeFileSync} from "node:fs";
import {tmpdir} from "node:os";
import {join} from "node:path";
import {existingCachePath} from "../cmake/cache.js";
import {repoRoot} from "../system/process.js";

describe("existingCachePath", () => {
  const tool = join(repoRoot, "package.json");
  let env: NodeJS.ProcessEnv = {};
  let buildDir = "";

  beforeAll(() => {
    buildDir = mkdtempSync(join(tmpdir(), "creact-cmake-test-"));
    writeFileSync(join(buildDir, "CMakeCache.txt"), [`CREACT_FOUND_EXE:FILEPATH=${tool}`, "CREACT_MISSING_EXE:FILEPATH=CREACT_MISSING_EXE-NOTFOUND"].join("\n"));
    env = {CREACT_BUILD_DIR: buildDir};
  });

  afterAll(() => {
    rmSync(buildDir, {recursive: true, force: true});
  });

  test("returns a cached path that exists", () => {
    expect(existingCachePath("CREACT_FOUND_EXE", env)).toBe(tool);
  });

  test("skips a NOTFOUND value", () => {
    expect(existingCachePath("CREACT_MISSING_EXE", env)).toBeNull();
  });

  test("skips a name the cache does not hold", () => {
    expect(existingCachePath("CREACT_UNKNOWN_EXE", env)).toBeNull();
  });
});
