import {cacheValue} from "../cmake/cache.js";

export type ShaderFormat = "SPIRV" | "DXIL" | "DXBC" | "MSL";

export const SHADER_FORMAT_EXT: Record<ShaderFormat, string> = {
  SPIRV: "spv",
  DXIL: "dxil",
  DXBC: "dxbc",
  MSL: "msl",
};

function isShaderFormat(value: string): value is ShaderFormat {
  return value in SHADER_FORMAT_EXT;
}

export function defaultShaderFormats(platform: NodeJS.Platform = process.platform): ShaderFormat[] {
  if (platform === "darwin") return ["SPIRV", "MSL"];

  if (platform === "win32") return ["SPIRV", "DXIL", "DXBC"];

  return ["SPIRV"];
}

export function parseShaderFormats(raw: string | undefined, platform: NodeJS.Platform = process.platform, warn: (message: string) => void = console.warn): ShaderFormat[] {
  if (!raw) return defaultShaderFormats(platform);

  const out: ShaderFormat[] = [];
  for (const part of raw.split(/[,;\s]+/).filter(Boolean)) {
    const upper = part.toUpperCase();
    if (isShaderFormat(upper)) out.push(upper);
    else warn(`[warn] ignoring unknown shader format "${part}"`);
  }

  return out.length > 0 ? out : defaultShaderFormats(platform);
}

export function configuredShaderFormats(env: NodeJS.ProcessEnv): ShaderFormat[] {
  return parseShaderFormats(env.CREACT_SHADER_FORMATS ?? cacheValue("CREACT_SHADER_FORMATS", env));
}
