import {join} from "node:path";
import {onPath, repoRoot, run} from "../system/process.js";
import {detectShell, setEnvCommand} from "../system/shell.js";
import {describePlan, planIsUsable, planShaderCompilers} from "../shaders/compilers.js";
import {configuredShaderFormats} from "../shaders/formats.js";
import {findShadercross, printShadercrossHelp} from "../shaders/shadercross.js";
import type {Check} from "../toolchain/check.js";
import {checkCMake} from "../toolchain/cmake.js";
import checkCompiler from "../toolchain/compiler.js";
import {checkNode} from "../toolchain/runtimes.js";
import {buildArgs, cmakePlan, configureArgs} from "./cmake-plan.js";
import setupOptions from "./options.js";
import type {CMakePlan, SetupOptions} from "./types.js";

class SetupStopped extends Error {}

function stepPrinter(total: number): (title: string) => void {
  let stepNo = 0;

  return (title) => {
    stepNo += 1;
    console.log("");
    console.log(`[${stepNo}/${total}] ${title}`);
  };
}

function abort(headline: string, fix: readonly string[]): never {
  console.error("");
  console.error(`[creact] ${headline}`);
  for (const line of fix) console.error(`  ${line}`);
  throw new SetupStopped(headline);
}

function requireCheck(check: Check): void {
  if (check.status === "PASS") {
    console.log(`  ${check.name}: ${check.detail}`);

    return;
  }

  if (check.status === "WARN") {
    console.log(`  [warn] ${check.name}: ${check.detail}`);
    for (const line of check.fix) console.log(`         ${line}`);

    return;
  }

  abort(`${check.name}: ${check.detail}`, check.fix);
}

function mustRun(options: SetupOptions, label: string, cmd: string, args: readonly string[], fix: readonly string[] = []): void {
  if (options.dryRun) {
    console.log(`  + ${cmd} ${args.join(" ")}`);

    return;
  }

  const code = run(cmd, args);
  if (code !== 0) abort(`${label} failed (exit ${code}).`, fix);
}

function reportNode(env: NodeJS.ProcessEnv): void {
  const node = checkNode(env);
  if (node.status === "PASS") return;

  console.log("");
  console.log(`  [${node.status}] ${node.name}: ${node.detail}`);
  for (const line of node.fix) console.log(`        ${line}`);
}

function stopForMissingShadercross(plan: string, env: NodeJS.ProcessEnv): never {
  console.error("");
  console.error(`[creact] No shadercross, and the fallbacks leave: ${plan}.`);
  console.error("[creact] The build would succeed and then fail to create an SDL3 GPU host, so setup stops here.");
  console.error("[creact] Re-run with --allow-missing-shadercross to build anyway.");
  console.error("");
  printShadercrossHelp(env);
  throw new SetupStopped("shadercross is missing");
}

function preflightShaders(options: SetupOptions, env: NodeJS.ProcessEnv): string | null {
  const shadercross = findShadercross(env);
  const shaderPlan = planShaderCompilers(configuredShaderFormats(env), shadercross, env);
  if (shadercross) {
    console.log(`  shadercross: ${shadercross}`);
  } else if (planIsUsable(shaderPlan)) {
    console.log(`  no shadercross, using ${describePlan(shaderPlan)}`);
    console.log("  The C++ build and scripts/build-shaders.ts both use these fallbacks.");
  } else if (options.allowMissingShadercross) {
    console.log(`  no shadercross, using ${describePlan(shaderPlan)}`);
    console.log("  continuing because --allow-missing-shadercross was passed.");
    console.log("  An SDL3 GPU host will fail to create on drivers that need the missing formats.");
  } else if (options.dryRun) {
    console.log(`  [warn] no shadercross, using ${describePlan(shaderPlan)}`);
    console.log("         A real run stops here. Pass --allow-missing-shadercross to build");
    console.log("         anyway, or install it: bun run check:shadercross");
  } else {
    stopForMissingShadercross(describePlan(shaderPlan), env);
  }

  return shadercross;
}

function reportConfiguredOnly(plan: CMakePlan, env: NodeJS.ProcessEnv): void {
  console.log("");
  console.log("Configured. Skipping the build (--skip-build).");
  console.log(`Build it with: cmake --build ${plan.buildDir} -j`);
  if (!onPath("cmake", env)) console.log(`  (cmake is not on PATH, so setup used ${plan.cmake})`);
}

function reportComplete(options: SetupOptions, plan: CMakePlan, env: NodeJS.ProcessEnv): void {
  console.log("");
  console.log("Setup complete.");
  console.log(`  binaries: ${plan.buildDir}`);
  if (!options.explicitBuildDir && plan.buildDir !== join(repoRoot, "build")) {
    console.log(`  tip: ${setEnvCommand("CREACT_BUILD_DIR", plan.buildDir, detectShell(env))} so the bun scripts look here first`);
  }
}

function setup(options: SetupOptions, env: NodeJS.ProcessEnv): number {
  const step = stepPrinter(options.skipBuild ? 4 : 5);

  console.log("creact setup");
  console.log(`  repo: ${repoRoot}`);

  step("bun install");
  mustRun(options, "bun install", process.execPath, ["install"]);

  step("build:tooling");
  mustRun(options, "bun run build:tooling", process.execPath, ["run", "build:tooling"]);
  reportNode(env);

  step("shader compiler preflight");
  const shadercross = preflightShaders(options, env);

  step("cmake configure");
  requireCheck(checkCMake(options.extraDefines, env));
  requireCheck(checkCompiler(env));

  const plan = cmakePlan(options, env);
  console.log(`  build dir: ${plan.buildDir}`);
  mustRun(options, "cmake configure", plan.cmake, configureArgs(options, plan, shadercross, env), [
    `Delete ${plan.buildDir} and re-run if the cache was created with a different generator.`,
  ]);

  if (options.skipBuild) {
    reportConfiguredOnly(plan, env);

    return 0;
  }

  step("cmake build");
  mustRun(options, "cmake build", plan.cmake, buildArgs(options, plan));
  reportComplete(options, plan, env);

  return 0;
}

export default function runSetup(args: readonly string[], env: NodeJS.ProcessEnv): number {
  try {
    return setup(setupOptions(args, env), env);
  } catch (error) {
    if (error instanceof SetupStopped) return 1;
    throw error;
  }
}
