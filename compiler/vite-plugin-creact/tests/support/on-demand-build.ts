import path from "node:path";
import type {InlineConfig} from "vite";

import type {CrPluginOptions} from "../../src/types";
import {buildProject} from "./vite-project";

export const PLUGIN_DIR = path.resolve(import.meta.dir, "../..");

export const BUILT_RUNTIME_ENTRY = path.resolve(PLUGIN_DIR, "..", "runtime-js", "dist", "index.js");

export const APP_PREAMBLE = `import {createRoot} from "@getcreact/creact";\nexport const root = createRoot();\n`;

export function markersIn(code: string, markers: Readonly<Record<string, string>>): string[] {
  return Object.entries(markers)
    .filter(([, marker]) => code.includes(marker))
    .map(([name]) => name)
    .sort();
}

export async function viteBundleCode(files: Record<string, string>, options: CrPluginOptions = {}, extra: InlineConfig = {}): Promise<string> {
  return (await buildProject(files, options, {root: PLUGIN_DIR, ...extra})).code;
}
