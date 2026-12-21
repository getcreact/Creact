import {describe, expect, test} from "bun:test";
import {readFileSync} from "node:fs";
import {join} from "node:path";

import {HTML_TAG_PRIMITIVES, PRIMITIVE_TYPES} from "../src/reconciler/elements/tags.js";

const SHIM_TAG_MAP = join(import.meta.dir, "../../vite-plugin-creact/src/jsx/tag-map.ts");

function shimTagMap(): Record<string, string> {
  const source = readFileSync(SHIM_TAG_MAP, "utf8");
  const body = /export const TAG_MAP[^{]*\{([\s\S]*?)\n\};/.exec(source)?.[1] ?? "";

  return Object.fromEntries(Array.from(body.matchAll(/^\s*(\w+): "(\w+)",/gm), ([, tag, primitive]) => [tag, primitive]));
}

describe("runtime tag mapping", () => {
  test("maps every HTML tag the compile-time shim maps, to the same primitive", () => {
    const shimmed = Object.entries(shimTagMap()).filter(([tag]) => !PRIMITIVE_TYPES.has(tag));

    expect(shimmed.length).toBeGreaterThan(50);
    expect({...HTML_TAG_PRIMITIVES} as Record<string, string>).toEqual(Object.fromEntries(shimmed));
  });
});
