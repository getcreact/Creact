import {describe, expect, test} from "bun:test";

import {PARSED_PROPERTY_EMITTERS, PROPERTY_EMITTER_GROUPS, emitParsedProperty} from "../src/emit/parsed-property";
import type {CrDropCategory, CrEmitContext} from "../src/types";

const DEDICATED_EMITTER_PROPERTIES: readonly string[] = [
  "padding",
  "margin",
  "inset",
  "gap",
  "row-gap",
  "column-gap",
  "border",
  "border-top",
  "border-right",
  "border-bottom",
  "border-left",
  "border-width",
  "border-top-width",
  "border-right-width",
  "border-bottom-width",
  "border-left-width",
  "border-style",
  "border-radius",
  "border-top-left-radius",
  "border-top-right-radius",
  "border-bottom-right-radius",
  "border-bottom-left-radius",
  "background",
  "border-color",
  "opacity",
  "flex-direction",
  "display",
  "position",
  "text-align",
  "font-weight",
  "line-height",
  "font-family",
  "flex",
  "flex-grow",
  "flex-shrink",
  "aspect-ratio",
  "overflow",
  "overflow-x",
  "overflow-y",
  "text-transform",
  "cursor",
  "appearance",
  "z-index",
  "transition",
  "transition-property",
  "transition-duration",
  "transition-timing-function",
  "transition-delay",
  "animation",
  "animation-name",
  "animation-duration",
  "animation-timing-function",
  "animation-delay",
  "animation-iteration-count",
  "animation-direction",
  "animation-fill-mode",
  "animation-play-state",
];

describe("parsed property dispatch table", () => {
  test("no property belongs to two groups", () => {
    const owners = new Map<string, string>();
    const clashes: string[] = [];
    for (const [group, table] of Object.entries(PROPERTY_EMITTER_GROUPS)) {
      for (const property of Object.keys(table)) {
        const owner = owners.get(property);
        if (owner === undefined) owners.set(property, group);
        else clashes.push(`${property}: ${owner} and ${group}`);
      }
    }

    expect(clashes).toEqual([]);
  });

  test("covers every property with a dedicated emitter", () => {
    const missing = DEDICATED_EMITTER_PROPERTIES.filter((property) => !(property in PARSED_PROPERTY_EMITTERS));

    expect(missing).toEqual([]);
  });

  test.each([
    ["padding", "margin"],
    ["flex-grow", "flex-shrink"],
    ["position", "text-align"],
    ["overflow", "overflow-x"],
    ["overflow", "overflow-y"],
    ["width", "height"],
  ])("%s and %s share an emitter", (first, second) => {
    const emitter = PARSED_PROPERTY_EMITTERS[first];

    expect(emitter).toBeFunction();
    expect(PARSED_PROPERTY_EMITTERS[second]).toBe(emitter);
  });
});

interface CrEmitProbe {
  readonly ctx: CrEmitContext;
  readonly drops: string[];
}

function emitProbe(): CrEmitProbe {
  const drops: string[] = [];
  const ctx: CrEmitContext = {
    out: {},
    vars: new Map(),
    warn: () => {},
    drop: (category: CrDropCategory, detail: string) => drops.push(`${category}: ${detail}`),
    conv: {rootFontSizePx: 16, emFontSizePx: 16, viewportWidth: 1280, viewportHeight: 720},
    isRuntimeVar: () => false,
  };

  return {ctx, drops};
}

describe("fallback emission", () => {
  test("reports a known keyword property with a value it cannot interpret", () => {
    const probe = emitProbe();
    emitParsedProperty(probe.ctx, "white-space", {type: "value"});

    expect(probe.ctx.out).toEqual({});
    expect(probe.drops).toEqual(["unsupported-value: white-space: cannot interpret value"]);
  });

  test("reports an unknown property", () => {
    const probe = emitProbe();
    emitParsedProperty(probe.ctx, "mask-type", "alpha");

    expect(probe.ctx.out).toEqual({});
    expect(probe.drops).toEqual(["unsupported-prop: mask-type"]);
  });

  test.each([
    ["white-space", "nowrap", {whiteSpace: "nowrap"}],
    ["tab-size", 4, {tabSize: 4}],
    ["word-break", {type: "ident", value: "break-all"}, {wordBreak: "break-all"}],
  ])("takes the %s value as-is", (property, value, out) => {
    const probe = emitProbe();
    emitParsedProperty(probe.ctx, property, value);

    expect(probe.ctx.out).toEqual(out);
    expect(probe.drops).toEqual([]);
  });
});
