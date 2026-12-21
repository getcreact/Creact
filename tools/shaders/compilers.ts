import {existingCachePath} from "../cmake/cache.js";
import {existingEnvPath, onPath} from "../system/process.js";
import {findInVulkanSdk, findInWindowsSdk} from "./sdk-tools.js";
import type {ShaderFormat} from "./formats.js";

type ShaderCompilerKind = "shadercross" | "glslc" | "dxc" | "fxc" | "spirv-cross";

export interface ShaderCompiler {
  readonly format: ShaderFormat;
  readonly kind: ShaderCompilerKind;
  readonly exe: string;
}

export interface ShaderCompilerPlan {
  compilers: ShaderCompiler[];
  skipped: ShaderFormat[];
}

type Finder = (env: NodeJS.ProcessEnv) => string | null;

function fromEnvOrCache(name: string, env: NodeJS.ProcessEnv): string | null {
  return existingEnvPath(name, env) ?? existingCachePath(name, env);
}

function firstFound(finders: readonly Finder[], env: NodeJS.ProcessEnv): string | null {
  for (const find of finders) {
    const exe = find(env);
    if (exe) return exe;
  }

  return null;
}

function findDxc(env: NodeJS.ProcessEnv): string | null {
  return firstFound([(e) => fromEnvOrCache("CREACT_DXC_EXE", e), (e) => findInWindowsSdk("dxc", e), (e) => onPath("dxc", e), (e) => findInVulkanSdk("dxc", e)], env);
}

function findFxc(env: NodeJS.ProcessEnv): string | null {
  return firstFound([(e) => fromEnvOrCache("CREACT_FXC_EXE", e), (e) => findInWindowsSdk("fxc", e), (e) => onPath("fxc", e)], env);
}

export function findGlslc(env: NodeJS.ProcessEnv): string | null {
  return firstFound([(e) => fromEnvOrCache("CREACT_GLSLC_EXE", e), (e) => onPath("glslc", e), (e) => findInVulkanSdk("glslc", e)], env);
}

function findSpirvCross(env: NodeJS.ProcessEnv): string | null {
  return firstFound([(e) => fromEnvOrCache("CREACT_SPIRV_CROSS_EXE", e), (e) => onPath("spirv-cross", e), (e) => findInVulkanSdk("spirv-cross", e)], env);
}

const FALLBACKS: Partial<Record<ShaderFormat, {kind: ShaderCompilerKind; find: Finder}>> = {
  SPIRV: {kind: "glslc", find: findGlslc},
  DXIL: {kind: "dxc", find: findDxc},
  DXBC: {kind: "fxc", find: findFxc},
  MSL: {kind: "spirv-cross", find: (env) => (findGlslc(env) ? findSpirvCross(env) : null)},
};

function fallbackCompiler(format: ShaderFormat, env: NodeJS.ProcessEnv): ShaderCompiler | null {
  const fallback = FALLBACKS[format];
  const exe = fallback?.find(env);
  if (!fallback || !exe) return null;

  return {format, kind: fallback.kind, exe};
}

export function planShaderCompilers(formats: readonly ShaderFormat[], shadercross: string | null, env: NodeJS.ProcessEnv): ShaderCompilerPlan {
  const plan: ShaderCompilerPlan = {compilers: [], skipped: []};
  for (const format of formats) {
    const compiler = shadercross ? {format, kind: "shadercross" as const, exe: shadercross} : fallbackCompiler(format, env);
    if (compiler) plan.compilers.push(compiler);
    else plan.skipped.push(format);
  }

  return plan;
}

export function primaryShaderFormat(platform: NodeJS.Platform = process.platform): ShaderFormat {
  if (platform === "darwin") return "MSL";

  if (platform === "win32") return "DXIL";

  return "SPIRV";
}

export function planIsUsable(plan: ShaderCompilerPlan, platform: NodeJS.Platform = process.platform): boolean {
  return plan.compilers.length > 0 && !plan.skipped.includes(primaryShaderFormat(platform));
}

export function describePlan(plan: ShaderCompilerPlan): string {
  const used = plan.compilers.map((c) => `${c.format} via ${c.kind}`).join(", ");
  const skipped = plan.skipped.length > 0 ? ` (no compiler for ${plan.skipped.join(", ")})` : "";

  return `${used || "nothing"}${skipped}`;
}
