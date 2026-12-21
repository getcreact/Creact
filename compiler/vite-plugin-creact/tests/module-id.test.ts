import {describe, expect, test} from "bun:test";

import {cleanModuleId, isJsxModule, isScriptModule} from "../src/module-id";

describe("cleanModuleId", () => {
  test.each([
    ["/app/a.tsx?v=1#x", "/app/a.tsx"],
    ["/app/a.tsx#x?v=1", "/app/a.tsx"],
    ["/app/a.css?inline", "/app/a.css"],
    ["/app/a.ts", "/app/a.ts"],
  ])("cleans %s to %s", (id, cleaned) => {
    expect(cleanModuleId(id)).toBe(cleaned);
  });
});

describe("isScriptModule", () => {
  test.each(["js", "jsx", "ts", "tsx", "mjs", "cjs", "mts", "cts"])("treats .%s as a script", (extension) => {
    expect(isScriptModule(`/app/a.${extension}?v=1`)).toBe(true);
  });

  test.each(["/app/a.css?x.ts", "/app/a.json#b.js"])("reads the extension of %s from the path, not the query or hash", (id) => {
    expect(isScriptModule(id)).toBe(false);
  });

  test("treats a script with a hash as a script", () => {
    expect(isScriptModule("/app/a.tsx#section")).toBe(true);
  });
});

describe("isJsxModule", () => {
  test.each([
    ["/app/a.tsx#x", true],
    ["/app/a.jsx?v=1", true],
    ["/app/a.ts", false],
    ["/app/a.css?x.tsx", false],
  ])("treats %s as JSX: %p", (id, expected) => {
    expect(isJsxModule(id)).toBe(expected);
  });
});
