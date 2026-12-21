import {existsSync} from "node:fs";
import {capture, isWindows, onPath} from "../system/process.js";
import {atLeast, parseVersion} from "../system/version.js";
import {type Check, fail, pass, warn} from "./check.js";
import probeVisualStudio from "./visual-studio.js";

const LABEL = "C++20 compiler";

const MIN_GCC_CLANG_MAJOR = 10;

function compilerInstallHint(): string[] {
  if (isWindows) {
    return ["Install Visual Studio 2022 Build Tools with the C++ workload, then run from a", '"x64 Native Tools Command Prompt", or install clang/gcc via MSYS2.'];
  }

  if (process.platform === "darwin") return ["xcode-select --install"];

  return ["sudo apt-get install build-essential  (gcc >= 10 or clang >= 10)"];
}

function checkMsvc(fix: readonly string[], env: NodeJS.ProcessEnv): Check | null {
  const cl = isWindows ? onPath("cl", env) : null;
  if (!cl) return null;

  const version = parseVersion(capture(cl, []).combined);
  const detail = version ? `MSVC ${version.raw}` : "MSVC";
  if (version && !atLeast(version, 19, 29)) {
    return fail(LABEL, `${detail} predates C++20 support`, fix);
  }

  return pass(LABEL, detail);
}

function probeUnixCompiler(exe: string): {version: string; ok: boolean} | null {
  const out = capture(exe, ["--version"]);
  if (!out.ok) return null;

  const first = out.stdout.split("\n")[0]?.trim() ?? exe;
  const version = parseVersion(first);

  return {version: first, ok: !version || version.major >= MIN_GCC_CLANG_MAJOR};
}

function checkUnixCompilers(fix: readonly string[], env: NodeJS.ProcessEnv): Check | null {
  const candidates = [env.CXX, "c++", "clang++", "g++"].filter((name): name is string => Boolean(name));
  for (const name of candidates) {
    const exe = existsSync(name) ? name : onPath(name, env);
    const probe = exe ? probeUnixCompiler(exe) : null;
    if (!probe) continue;

    if (!probe.ok) return fail(LABEL, `${probe.version} is too old`, fix);

    return pass(LABEL, probe.version);
  }

  return null;
}

function checkVisualStudioOffPath(env: NodeJS.ProcessEnv): Check | null {
  const vs = isWindows ? probeVisualStudio(env) : null;
  if (!vs) return null;

  const label = vs.version ? `Visual Studio ${vs.version}` : "Visual Studio";

  return warn(LABEL, `${label}, but cl.exe is not on PATH`, [
    `Found by vswhere: ${vs.path}`,
    "CMake's Visual Studio generator finds this toolset by itself, so the default",
    "`bun run setup` works as is.",
    "Ninja and the other single-config generators do need cl.exe on PATH: start a",
    '"x64 Native Tools Command Prompt for VS" and re-run there.',
  ]);
}

export default function checkCompiler(env: NodeJS.ProcessEnv): Check {
  const fix = compilerInstallHint();

  return checkMsvc(fix, env) ?? checkUnixCompilers(fix, env) ?? checkVisualStudioOffPath(env) ?? fail(LABEL, "no C++ compiler found", fix);
}
