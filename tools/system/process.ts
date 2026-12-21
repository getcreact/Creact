import {spawnSync} from "node:child_process";
import {accessSync, constants, existsSync, statSync} from "node:fs";
import {delimiter, dirname, isAbsolute, join, resolve} from "node:path";
import {fileURLToPath} from "node:url";

export const repoRoot = resolve(dirname(fileURLToPath(import.meta.url)), "..", "..");

export const isWindows = process.platform === "win32";

export function exeName(name: string, windows = isWindows): string {
  return windows ? `${name}.exe` : name;
}

export function existingEnvPath(name: string, env: NodeJS.ProcessEnv): string | null {
  const value = env[name];

  return value && existsSync(value) ? value : null;
}

export function repoPath(path: string): string {
  return isAbsolute(path) ? path : join(repoRoot, path);
}

function isRunnable(path: string): boolean {
  try {
    if (!statSync(path).isFile()) return false;
    if (!isWindows) accessSync(path, constants.X_OK);

    return true;
  } catch {
    return false;
  }
}

export function onPath(name: string, env: NodeJS.ProcessEnv): string | null {
  const exts = isWindows ? (env.PATHEXT ?? ".EXE;.CMD;.BAT").split(";") : [""];
  for (const dir of (env.PATH ?? "").split(delimiter)) {
    if (!dir) continue;

    for (const ext of exts) {
      const lower = join(dir, name + ext.toLowerCase());
      if (isRunnable(lower)) return lower;

      const upper = join(dir, name + ext);
      if (isRunnable(upper)) return upper;
    }
  }

  return null;
}

interface Captured {
  ok: boolean;
  status: number | null;
  stdout: string;
  stderr: string;
  combined: string;
}

export function capture(cmd: string, args: readonly string[], cwd = repoRoot): Captured {
  const r = spawnSync(cmd, args, {cwd, encoding: "utf8", windowsHide: true});
  const spawnFailure = typeof r.status !== "number" ? (r.error?.message ?? "") : "";
  const stdout = r.stdout ?? "";
  const stderr = r.stderr || spawnFailure;

  return {
    ok: r.status === 0,
    status: r.status,
    stdout,
    stderr,
    combined: `${stdout}\n${stderr}`.trim(),
  };
}

export function run(cmd: string, args: readonly string[], cwd = repoRoot): number {
  const r = spawnSync(cmd, args, {cwd, stdio: "inherit", windowsHide: true});
  if (typeof r.status === "number") return r.status;

  const why = r.error?.message || (r.signal ? `killed by ${r.signal}` : "unknown error");
  console.error(`[creact] could not run "${cmd}": ${why}`);

  return 127;
}
