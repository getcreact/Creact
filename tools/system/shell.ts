import {isWindows} from "./process.js";

export type Shell = "posix" | "powershell" | "cmd";

export function detectShell(env: NodeJS.ProcessEnv, windows = isWindows): Shell {
  if (!windows || env.SHELL || env.MSYSTEM) return "posix";

  const psModulePaths = (env.PSModulePath ?? "").split(";").filter(Boolean);

  return psModulePaths.length >= 3 ? "powershell" : "cmd";
}

export function setEnvCommand(name: string, value: string, shell: Shell): string {
  if (shell === "powershell") return `$env:${name} = "${value}"`;

  if (shell === "cmd") return `set ${name}=${value}`;

  return `export ${name}="${value}"`;
}
