import {describePlan, planIsUsable, planShaderCompilers, primaryShaderFormat} from "../shaders/compilers.js";
import {configuredShaderFormats} from "../shaders/formats.js";
import {findShadercross, shadercrossInstallHelp} from "../shaders/shadercross.js";
import {detectShell} from "../system/shell.js";
import {type Check, fail, pass, warn} from "./check.js";

const NAME = "shader compilers";

const FALLBACK_HELP = [
  "Without shadercross, creact compiles each format with a per-format fallback:",
  "  DXIL  dxc   (Windows SDK or Vulkan SDK, CREACT_DXC_EXE overrides)",
  "  DXBC  fxc   (Windows SDK)",
  "  SPIRV glslc (Vulkan SDK)",
  "  MSL   glslc + spirv-cross (Vulkan SDK, or brew install shaderc spirv-cross)",
];

export default function checkShaderCompilers(env: NodeJS.ProcessEnv): Check {
  const shadercross = findShadercross(env);
  if (shadercross) return pass(NAME, `shadercross: ${shadercross}`);

  const plan = planShaderCompilers(configuredShaderFormats(env), null, env);
  const detail = `no shadercross, using ${describePlan(plan)}`;
  if (!planIsUsable(plan)) {
    return fail(NAME, `${detail}, so SDL3 GPU pipelines will render nothing`, [...FALLBACK_HELP, "", ...shadercrossInstallHelp(process.platform, detectShell(env))]);
  }

  if (plan.skipped.length === 0) return pass(NAME, detail);

  return warn(NAME, detail, [
    `${primaryShaderFormat()} serves this platform's default SDL3 GPU driver, so the build is usable.`,
    ...FALLBACK_HELP,
    "Install shadercross to produce every format: bun run check:shadercross",
  ]);
}
