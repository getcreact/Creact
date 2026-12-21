import {describe, expect, test} from "bun:test";
import {type ShaderCompilerPlan, describePlan, planIsUsable, planShaderCompilers, primaryShaderFormat} from "../shaders/compilers.js";

const windowsSdkOnly: ShaderCompilerPlan = {
  compilers: [
    {format: "DXIL", kind: "dxc", exe: "dxc.exe"},
    {format: "DXBC", kind: "fxc", exe: "fxc.exe"},
  ],
  skipped: ["SPIRV"],
};

describe("shader compiler plan", () => {
  test("shadercross compiles every requested format", () => {
    const plan = planShaderCompilers(["SPIRV", "DXIL", "DXBC"], "shadercross.exe", {});
    expect(plan.skipped).toEqual([]);
    expect(plan.compilers.map((c) => c.kind)).toEqual(["shadercross", "shadercross", "shadercross"]);
  });

  test("the primary format follows each platform's default SDL3 GPU driver", () => {
    expect(primaryShaderFormat("win32")).toBe("DXIL");
    expect(primaryShaderFormat("darwin")).toBe("MSL");
    expect(primaryShaderFormat("linux")).toBe("SPIRV");
  });

  test("the Windows SDK alone is enough on Windows but not elsewhere", () => {
    expect(planIsUsable(windowsSdkOnly, "win32")).toBe(true);
    expect(planIsUsable(windowsSdkOnly, "linux")).toBe(false);
  });

  test("an empty plan is never usable", () => {
    expect(planIsUsable({compilers: [], skipped: []}, "linux")).toBe(false);
  });

  test("the description names each compiler and every skipped format", () => {
    expect(describePlan(windowsSdkOnly)).toBe("DXIL via dxc, DXBC via fxc (no compiler for SPIRV)");
  });
});
