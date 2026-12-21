import {describe, expect, test} from "bun:test";

import cachedSortKey from "../src/globals/intl/collation/key-cache.js";
import type {SortKey} from "../src/globals/intl/collation/types.js";
import {tailoringFor} from "../src/globals/intl/collation/tailoring.js";

const ENGLISH_KEY_OPTIONS = {
  tailoring: tailoringFor("en", "US", "default"),
  strength: 3,
  caseLevel: false,
  caseFirst: "false",
  numeric: false,
  shifted: false,
} as const;

describe("cachedSortKey", () => {
  test("caches the key of a short string", () => {
    const cache = new Map<string, SortKey>();
    const key = cachedSortKey(cache, "short", ENGLISH_KEY_OPTIONS);

    expect(cache.get("short")).toBe(key);
  });

  test("does not cache the key of a long string", () => {
    const cache = new Map<string, SortKey>();
    cachedSortKey(cache, "long ".repeat(100), ENGLISH_KEY_OPTIONS);

    expect(cache.size).toBe(0);
  });
});
