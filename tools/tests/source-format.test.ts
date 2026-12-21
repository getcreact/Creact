import {describe, expect, test} from "bun:test";
import {tsStringArray} from "../generate/source-format.js";

describe("tsStringArray", () => {
  test("writes one quoted item per line", () => {
    expect(tsStringArray("KEYS", ["width", 'say "hi"'], {exported: false})).toBe('const KEYS: readonly string[] = [\n  "width",\n  "say \\"hi\\"",\n];');
  });

  test("exports the constant on request", () => {
    expect(tsStringArray("KEYS", ["width"], {exported: true})).toBe('export const KEYS: readonly string[] = [\n  "width",\n];');
  });
});
