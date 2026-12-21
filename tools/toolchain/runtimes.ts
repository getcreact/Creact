import {readFileSync} from "node:fs";
import {join} from "node:path";
import {capture, isWindows, onPath, repoRoot} from "../system/process.js";
import {atLeast, parseVersion, rangeAllows, toolVersion} from "../system/version.js";
import {type Check, fail, pass, warn} from "./check.js";

const VITE_NODE_RANGE_FALLBACK = "^20.19.0 || >=22.12.0";

export function checkBun(): Check {
  const fix = ["Install or update Bun: https://bun.sh/docs/installation  (bun upgrade)"];
  const version = parseVersion(Bun.version);
  if (!version) return fail("bun >= 1.1", "unknown version", fix);

  if (!atLeast(version, 1, 1)) return fail("bun >= 1.1", `${version.raw} is too old`, fix);

  return pass("bun >= 1.1", version.raw);
}

function viteNodeRange(): string {
  try {
    const pkg = JSON.parse(readFileSync(join(repoRoot, "node_modules", "vite", "package.json"), "utf8"));

    return pkg.engines?.node ?? VITE_NODE_RANGE_FALLBACK;
  } catch {
    return VITE_NODE_RANGE_FALLBACK;
  }
}

function nodeInstallHint(): string {
  if (process.platform === "darwin") {
    return "brew install node@22   (or use nvm/fnm: nvm install 22 && nvm use 22)";
  }

  if (isWindows) return "winget install OpenJS.NodeJS.LTS   (or use nvm-windows)";

  return "Install Node 22 LTS: https://nodejs.org/en/download  (or use nvm/fnm)";
}

function nodeArchMismatch(exe: string, versionText: string): Check | null {
  const arch = capture(exe, ["-p", "process.arch"]).stdout.trim();
  if (!arch || arch === process.arch) return null;

  return warn("node", `${versionText} is ${arch}, but bun is ${process.arch}`, [
    `vite will look for @rollup/rollup-${process.platform}-${arch}, which bun did not install.`,
    `Use a node built for ${process.arch}, or rm -rf node_modules && bun install under this node.`,
  ]);
}

export function checkNode(env: NodeJS.ProcessEnv): Check {
  const range = viteNodeRange();
  const exe = onPath("node", env);
  const fix = ["vite's CLI runs under node, so any app built with vite-plugin-creact", "fails to build on an unsupported version.", nodeInstallHint()];
  if (!exe) {
    return warn("node", "not found on PATH", ["Bun will try to run vite itself, which is untested here.", ...fix]);
  }

  const version = toolVersion(exe);
  if (!version) return fail("node", "could not parse `node --version`", fix);

  if (!rangeAllows(range, version)) {
    return fail("node", `${version.raw}: vite needs ${range}`, fix);
  }

  return nodeArchMismatch(exe, version.raw) ?? pass("node", `${version.raw} (vite needs ${range})`);
}
