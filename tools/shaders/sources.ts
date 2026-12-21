import {readdirSync} from "node:fs";
import {join} from "node:path";
import {repoRoot} from "../system/process.js";
import type {ShaderSource} from "./types.js";

export const SHADER_SOURCE_DIR = join(repoRoot, "runtime", "shaders");

const HLSL_EXT = ".hlsl";

function shaderSource(file: string): ShaderSource | null {
  if (!file.endsWith(HLSL_EXT)) return null;

  const stem = file.slice(0, -HLSL_EXT.length);
  const dot = stem.lastIndexOf(".");
  if (dot < 0) return null;

  const stage = stem.slice(dot + 1);
  if (stage !== "vert" && stage !== "frag") return null;

  return {stage, name: stem.slice(0, dot), file};
}

export function hlslSources(): ShaderSource[] {
  return readdirSync(SHADER_SOURCE_DIR)
    .map(shaderSource)
    .filter((src): src is ShaderSource => src !== null)
    .sort((a, b) => a.file.localeCompare(b.file));
}
