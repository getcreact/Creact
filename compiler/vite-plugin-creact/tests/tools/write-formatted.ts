import {spawnSync} from "node:child_process";
import {writeFileSync} from "node:fs";
import {createRequire} from "node:module";
import {basename} from "node:path";

const BIOME_BIN = createRequire(import.meta.url).resolve("@biomejs/biome/bin/biome");

function formatWithBiome(path: string, content: string): string {
  const result = spawnSync(process.execPath, [BIOME_BIN, "format", `--stdin-file-path=${basename(path)}`], {
    input: content,
    encoding: "utf8",
    windowsHide: true,
  });
  if (result.status !== 0) throw new Error(`biome format failed for ${path}: ${result.stderr}`);

  return result.stdout;
}

export function writeFormatted(path: string, content: string): void {
  writeFileSync(path, formatWithBiome(path, content));
}
