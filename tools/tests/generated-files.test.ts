import {describe, expect, test} from "bun:test";
import {readFileSync} from "node:fs";
import {join} from "node:path";
import {staleFiles} from "../generate/generated-files.js";
import {repoRoot} from "../system/process.js";

const packageJson = readFileSync(join(repoRoot, "package.json"), "utf8");

describe("staleFiles", () => {
  test("a file whose content matches is fresh", () => {
    expect(staleFiles([{path: "package.json", content: packageJson}])).toEqual([]);
  });

  test("a file whose content differs is stale", () => {
    const changed = {path: "package.json", content: `${packageJson}\n`};
    expect(staleFiles([changed])).toEqual([changed]);
  });

  test("a missing file with content is stale", () => {
    const missing = {path: "tools/tests/no-such-generated-file.ts", content: "x"};
    expect(staleFiles([missing])).toEqual([missing]);
  });

  test("a missing file with empty content is fresh", () => {
    expect(staleFiles([{path: "tools/tests/no-such-generated-file.ts", content: ""}])).toEqual([]);
  });

  test("binary content is compared byte for byte", () => {
    const bytes = new Uint8Array(readFileSync(join(repoRoot, "package.json")));
    const truncated = {path: "package.json", content: bytes.subarray(1)};
    expect(staleFiles([{path: "package.json", content: bytes}, truncated])).toEqual([truncated]);
  });
});
