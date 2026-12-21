import {describe, expect, test} from "bun:test";
import {capabilitiesTs, parseNativeCapabilities, readNativeCapabilities} from "../generate/capabilities/native-capabilities.js";
import type {NativeKeySources} from "../generate/capabilities/types.js";
import {repoRoot} from "../system/process.js";

const PAINT = `
  struct PaintKeyEntry { std::string_view name; PaintKey key; };
  constexpr PaintKeyEntry kPaintKeys[] = {
      {"opacity", PaintKey::Opacity},
      {"color", PaintKey::Color},
      {"opacity", PaintKey::Opacity},
  };
  bool after = lookup({"notAKey", 1});
`;

const LAYOUT = `
  constexpr StyleKey kStyleKeys[] = {
      {"width", {1, 2}},
      {"flexDirection", containerKeyword<&LayoutSpec::flexDirection, directionKeyword>},
      { "gap" , gap},
  };
`;

const MOTION = `
  const std::array<std::string, static_cast<size_t>(TimingKey::Count)> kTimingKeys = {
      "transition", "animationName",
      "animation",
  };
  const std::string &timingKeyName(TimingKey key) { return kTimingKeys[static_cast<size_t>(key)]; }
`;

const SOURCES: NativeKeySources = {paint: PAINT, layout: LAYOUT, motion: MOTION};

const EXPECTED_TS = `const NATIVE_PAINT_KEYS: readonly string[] = [
  "color",
  "opacity",
];

const NATIVE_LAYOUT_KEYS: readonly string[] = [
  "width",
];

const NATIVE_MOTION_KEYS: readonly string[] = [
  "transition",
];

export const NATIVE_KEYS: ReadonlySet<string> = new Set([
  ...NATIVE_PAINT_KEYS,
  ...NATIVE_LAYOUT_KEYS,
  ...NATIVE_MOTION_KEYS,
]);
`;

function parseLayout(layout: string): () => unknown {
  return () => parseNativeCapabilities({...SOURCES, layout});
}

describe("native key tables", () => {
  test("keys come out sorted and without duplicates", () => {
    expect(parseNativeCapabilities(SOURCES).paint).toEqual(["color", "opacity"]);
  });

  test("only the first string of each entry is a key", () => {
    expect(parseNativeCapabilities(SOURCES).layout).toEqual(["flexDirection", "gap", "width"]);
  });

  test("the motion table is a plain list of names", () => {
    expect(parseNativeCapabilities(SOURCES).motion).toEqual(["animation", "animationName", "transition"]);
  });

  test("a missing table is an error", () => {
    expect(parseLayout("constexpr StyleKey kOtherKeys[] = {};")).toThrow("capabilities: kStyleKeys[] not found in runtime/src/layout/yoga/style_to_yoga.cpp");
  });

  test("a declaration without an initializer is an error", () => {
    expect(parseLayout(`void f() { use({"width", 1}); } extern StyleKey kStyleKeys[];`)).toThrow("capabilities: kStyleKeys[] not found");
  });

  test("an initializer without braces is an error", () => {
    expect(parseLayout("constexpr StyleKey kStyleKeys[] = ;")).toThrow("capabilities: kStyleKeys[] not found");
  });

  test("an unterminated table is an error", () => {
    expect(parseLayout(`constexpr StyleKey kStyleKeys[] = { {"width", {1, 2}},`)).toThrow("capabilities: unterminated kStyleKeys[]");
  });

  test("an empty table is an error", () => {
    expect(parseLayout("constexpr StyleKey kStyleKeys[] = {};")).toThrow("capabilities: no keys found for kStyleKeys[]");
  });

  test("a table without quoted keys is an error", () => {
    expect(parseLayout("constexpr StyleKey kStyleKeys[] = {width, height};")).toThrow("capabilities: no keys found for kStyleKeys[]");
  });
});

describe("runtime sources", () => {
  test("reads every table from the real runtime sources", () => {
    const capabilities = readNativeCapabilities(repoRoot);
    expect(capabilities.paint).toContain("opacity");
    expect(capabilities.layout).toContain("flexDirection");
    expect(capabilities.motion).toContain("transitionDuration");
  });
});

describe("generated capability file", () => {
  test("lists each subsystem privately and exports their union", () => {
    const source = capabilitiesTs({
      paint: ["color", "opacity"],
      layout: ["width"],
      motion: ["transition"],
    });
    expect(source).toBe(EXPECTED_TS);
  });
});
