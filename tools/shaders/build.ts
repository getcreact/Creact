import {spawnSync} from "node:child_process";
import {existsSync, mkdirSync, readdirSync, rmSync} from "node:fs";
import {join, resolve} from "node:path";
import {option, positionals} from "../cli/args.js";
import {type ShaderCompilerPlan, planIsUsable, planShaderCompilers, primaryShaderFormat} from "./compilers.js";
import {SHADER_FORMAT_EXT, type ShaderFormat, parseShaderFormats} from "./formats.js";
import {findShadercross, printShadercrossHelp} from "./shadercross.js";
import {hlslSources, SHADER_SOURCE_DIR} from "./sources.js";
import {shaderTarget} from "./targets.js";
import type {ShaderTarget} from "./types.js";

function outputDir(args: readonly string[]): string | null {
  const outDir = positionals(args, ["formats"])[0];
  if (!outDir) {
    console.error("usage: bun run scripts/build-shaders.ts <output-dir> [--formats SPIRV,DXIL,...]");

    return null;
  }

  const absOut = resolve(outDir);
  if (!existsSync(absOut)) mkdirSync(absOut, {recursive: true});

  return absOut;
}

function requestedFormats(args: readonly string[], env: NodeJS.ProcessEnv): ShaderFormat[] {
  return parseShaderFormats(option(args, "formats") ?? env.CREACT_SHADER_FORMATS);
}

function cleanOutputs(outDir: string): void {
  const suffixes = Object.values(SHADER_FORMAT_EXT).map((e) => `.${e}`);
  for (const file of readdirSync(outDir)) {
    if (!suffixes.some((s) => file.endsWith(s))) continue;

    rmSync(join(outDir, file), {force: true});
  }
}

function runStep(target: ShaderTarget, cmd: string, args: readonly string[]): boolean {
  const r = spawnSync(cmd, args, {encoding: "utf8", cwd: target.cwd});
  if (r.status !== 0) {
    const why = (r.stderr || r.stdout || r.error?.message || "unknown error").trim();
    console.error(`[fail] ${target.failName}: ${why}`);

    return false;
  }

  return true;
}

function compile(target: ShaderTarget): boolean {
  rmSync(target.outFile, {force: true});
  if (!target.pre) return runStep(target, target.cmd, target.args);

  const ok = runStep(target, target.pre.cmd, target.pre.args) && runStep(target, target.cmd, target.args);
  rmSync(target.pre.intermediate, {force: true});

  return ok;
}

function compileAll(targets: readonly ShaderTarget[]): number {
  let failed = 0;
  for (const target of targets) {
    if (!compile(target)) {
      failed++;
      continue;
    }

    console.log(`[ok]   ${target.name} -> ${target.outFile}`);
  }

  return failed;
}

function reportPlan(plan: ShaderCompilerPlan, usable: boolean): void {
  for (const c of plan.compilers) console.log(`${c.format.padEnd(6)} ${c.kind}: ${c.exe}`);
  if (plan.skipped.length === 0) return;

  if (usable) {
    const skipped = plan.skipped.join(", ");
    console.log(`[skip] ${skipped}: no compiler, but ${primaryShaderFormat()} serves the default driver`);

    return;
  }

  const bar = "!".repeat(70);
  console.error("");
  console.error(bar);
  console.error(`!! No compiler for ${plan.skipped.join(", ")}. Run \`bun run doctor\`.`);
  console.error("!! SDL3 GPU pipelines that need it self-disable and render nothing.");
  console.error(bar);
  console.error("");
}

function build(formats: readonly ShaderFormat[], outDir: string, env: NodeJS.ProcessEnv): number {
  const plan = planShaderCompilers(formats, findShadercross(env), env);
  const usable = planIsUsable(plan);
  reportPlan(plan, usable);
  if (!usable) {
    printShadercrossHelp(env);

    return 1;
  }

  const sources = hlslSources();
  if (sources.length === 0) {
    console.error(`[fail] no .vert.hlsl/.frag.hlsl sources in ${SHADER_SOURCE_DIR}`);

    return 1;
  }

  cleanOutputs(outDir);
  const targets = plan.compilers.flatMap((c) => sources.map((src) => shaderTarget(c, src, outDir, env)));

  return compileAll(targets);
}

export default function buildShaders(args: readonly string[], env: NodeJS.ProcessEnv): number {
  const outDir = outputDir(args);
  if (!outDir) return 2;

  const failed = build(requestedFormats(args, env), outDir, env);
  if (failed === 0) return 0;

  console.error("");
  console.error(`${failed} shader target(s) failed.`);

  return 1;
}
