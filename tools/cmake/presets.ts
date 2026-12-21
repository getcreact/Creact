import {existsSync, readFileSync} from "node:fs";
import {join, resolve} from "node:path";
import {repoRoot} from "../system/process.js";

interface Preset {
  readonly name: string;
  readonly inherits?: string | string[];
  readonly binaryDir?: string;
}

export interface CMakePresets {
  readonly configure: readonly Preset[];
  readonly build: readonly Preset[];
}

export function readPresets(): CMakePresets {
  const file = join(repoRoot, "CMakePresets.json");
  if (!existsSync(file)) return {configure: [], build: []};

  try {
    const json = JSON.parse(readFileSync(file, "utf8"));

    return {configure: json.configurePresets ?? [], build: json.buildPresets ?? []};
  } catch (err) {
    console.warn(`  [warn] CMakePresets.json is unreadable (${String(err)}), using plain cmake`);

    return {configure: [], build: []};
  }
}

export function resolveBinaryDir(presets: readonly Preset[], name: string): string | null {
  const seen = new Set<string>();
  let current = presets.find((preset) => preset.name === name);
  while (current && !seen.has(current.name)) {
    seen.add(current.name);
    if (current.binaryDir) {
      return resolve(
        repoRoot,
        current.binaryDir.replace(/\$\{sourceDir\}/g, () => repoRoot),
      );
    }

    const parent = Array.isArray(current.inherits) ? current.inherits[0] : current.inherits;
    current = parent ? presets.find((preset) => preset.name === parent) : undefined;
  }

  return null;
}
