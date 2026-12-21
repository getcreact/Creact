import {existsSync, readdirSync} from "node:fs";
import {join} from "node:path";
import {capture, exeName, isWindows} from "../system/process.js";

const KITS_ROOT_KEYS = ["HKLM\\SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots", "HKLM\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows Kits\\Installed Roots"];

function hostArch(): string {
  if (process.arch === "arm64") return "arm64";

  if (process.arch === "x64") return "x64";

  return "x86";
}

function registryKitsRoot(key: string): string | null {
  const r = capture("reg", ["query", key, "/v", "KitsRoot10"]);
  if (!r.ok) return null;

  const hit = /KitsRoot10\s+REG_\w+\s+(.+)/.exec(r.stdout);

  return hit?.[1]?.trim() ?? null;
}

function kitsRoots(env: NodeJS.ProcessEnv): string[] {
  const roots: string[] = [];
  for (const key of KITS_ROOT_KEYS) {
    const root = registryKitsRoot(key);
    if (root) roots.push(root);
  }

  if (env.WindowsSdkDir) roots.push(env.WindowsSdkDir);

  const programFilesX86 = env["ProgramFiles(x86)"];
  if (programFilesX86) roots.push(join(programFilesX86, "Windows Kits", "10"));

  return [...new Set(roots)];
}

function compareVersionsDescending(a: string, b: string): number {
  return b.localeCompare(a, undefined, {numeric: true});
}

function versionedBinDirs(root: string, arch: string): string[] {
  const bin = join(root, "bin");
  if (!existsSync(bin)) return [];

  const versions = readdirSync(bin)
    .filter((name) => name.startsWith("10."))
    .sort(compareVersionsDescending);

  return [...versions.map((version) => join(bin, version, arch)), join(bin, arch)];
}

function windowsSdkBinDirs(env: NodeJS.ProcessEnv): string[] {
  if (!isWindows) return [];

  const arch = hostArch();
  const dirs: string[] = [];
  if (env.WindowsSdkVerBinPath) dirs.push(join(env.WindowsSdkVerBinPath, arch));

  for (const root of kitsRoots(env)) dirs.push(...versionedBinDirs(root, arch));

  return dirs;
}

export function findInWindowsSdk(name: string, env: NodeJS.ProcessEnv): string | null {
  for (const dir of windowsSdkBinDirs(env)) {
    const candidate = join(dir, exeName(name));
    if (existsSync(candidate)) return candidate;
  }

  return null;
}

export function findInVulkanSdk(name: string, env: NodeJS.ProcessEnv): string | null {
  const sdk = env.VULKAN_SDK;
  if (!sdk) return null;

  for (const bin of ["Bin", "bin"]) {
    const candidate = join(sdk, bin, exeName(name));
    if (existsSync(candidate)) return candidate;
  }

  return null;
}
