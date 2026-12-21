import {mkdirSync, mkdtempSync, rmSync, writeFileSync} from "node:fs";
import {tmpdir} from "node:os";
import path from "node:path";
import type {Plugin, UserConfig} from "vite";

import creact from "../../src/index";
import type {CrPluginOptions} from "../../src/types";

export const REACT_DOM_BUILD = ["react-dom/index.js", "react-dom/client.js", "react-dom/server.js"];

const buildDirs: string[] = [];

export function writeRuntimeBuild(files: readonly string[]): string {
  const dir = mkdtempSync(path.join(tmpdir(), "creact-runtime-"));
  buildDirs.push(dir);
  for (const file of ["index.js", ...files]) {
    mkdirSync(path.dirname(path.join(dir, file)), {recursive: true});
    writeFileSync(path.join(dir, file), "export {};");
  }

  return path.join(dir, "index.js");
}

export function removeRuntimeBuilds(): void {
  for (const dir of buildDirs.splice(0)) rmSync(dir, {recursive: true, force: true});
}

export function runConfigHooks(config: UserConfig, options?: CrPluginOptions): UserConfig {
  for (const plugin of creact(options) as Plugin[]) {
    const hook = plugin.config;
    if (typeof hook === "function") (hook as (config: UserConfig, env: unknown) => void)(config, {command: "serve", mode: "development"});
  }

  return config;
}
