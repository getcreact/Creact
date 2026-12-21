import {dirname, join} from "node:path";
import {type ShaderCompiler, findGlslc} from "./compilers.js";
import {SHADER_FORMAT_EXT} from "./formats.js";
import {SHADER_SOURCE_DIR} from "./sources.js";
import type {ShaderSource, ShaderStep, ShaderTarget} from "./types.js";

function spirvPreStep(src: ShaderSource, outFile: string, env: NodeJS.ProcessEnv): ShaderStep {
  const intermediate = intermediateSpvPath(outFile);
  const glslc: ShaderCompiler = {format: "SPIRV", kind: "glslc", exe: findGlslc(env) ?? "glslc"};

  return {cmd: glslc.exe, args: compilerArgs(glslc, src, intermediate), intermediate};
}

export function shaderTarget(compiler: ShaderCompiler, src: ShaderSource, outDir: string, env: NodeJS.ProcessEnv): ShaderTarget {
  const ext = SHADER_FORMAT_EXT[compiler.format];
  const stem = `${src.name}.${src.stage}`;
  const outFile = join(outDir, `${stem}.${ext}`);

  return {
    name: stem,
    failName: `${stem} -> ${ext} (${compiler.kind})`,
    outFile,
    cmd: compiler.exe,
    args: compilerArgs(compiler, src, outFile),
    cwd: dirname(compiler.exe),
    pre: compiler.kind === "spirv-cross" ? spirvPreStep(src, outFile, env) : undefined,
  };
}

function intermediateSpvPath(outFile: string): string {
  return `${outFile}.tmp.spv`;
}

function compilerArgs(compiler: ShaderCompiler, src: ShaderSource, outFile: string): string[] {
  const hlsl = join(SHADER_SOURCE_DIR, src.file);
  const profile = src.stage === "vert" ? "vs" : "ps";
  switch (compiler.kind) {
    case "glslc":
      return [`-fshader-stage=${src.stage}`, join(SHADER_SOURCE_DIR, `${src.name}.${src.stage}.glsl`), "-o", outFile, "--target-env=vulkan1.0"];
    case "dxc":
      return ["-nologo", "-T", `${profile}_6_0`, "-E", "main", "-Fo", outFile, hlsl];
    case "fxc":
      return ["-nologo", "-T", `${profile}_5_1`, "-E", "main", "-Fo", outFile, hlsl];
    case "spirv-cross":
      return [intermediateSpvPath(outFile), "--msl", "--msl-version", "20100", "--msl-decoration-binding", "--output", outFile];
    case "shadercross":
      return [hlsl, "-s", "HLSL", "-d", compiler.format, "-t", src.stage === "vert" ? "vertex" : "fragment", "-e", "main", "-o", outFile];
  }
}
