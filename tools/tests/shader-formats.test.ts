import {describe, expect, test} from "bun:test";
import {defaultShaderFormats, parseShaderFormats} from "../shaders/formats.js";

describe("shader formats", () => {
  test("defaults match runtime/cmake/shaders.cmake per platform", () => {
    expect(defaultShaderFormats("linux")).toEqual(["SPIRV"]);
    expect(defaultShaderFormats("darwin")).toEqual(["SPIRV", "MSL"]);
    expect(defaultShaderFormats("win32")).toEqual(["SPIRV", "DXIL", "DXBC"]);
  });

  test("an explicit list overrides the platform default", () => {
    expect(parseShaderFormats("spirv", "win32")).toEqual(["SPIRV"]);
    expect(parseShaderFormats("SPIRV;MSL", "linux")).toEqual(["SPIRV", "MSL"]);
  });

  test("unknown names are dropped with a warning", () => {
    const warnings: string[] = [];
    expect(parseShaderFormats("SPIRV,WGSL", "linux", (m) => warnings.push(m))).toEqual(["SPIRV"]);
    expect(warnings).toHaveLength(1);
  });
});
