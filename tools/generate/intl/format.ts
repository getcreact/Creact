import {join} from "node:path";
import {exeName, repoRoot} from "../../system/process.js";

const BIOME = join(repoRoot, "node_modules", ".bin", exeName("biome"));

export function formatWithBiome(path: string, content: string): string {
  const result = Bun.spawnSync([BIOME, "format", `--stdin-file-path=${path}`], {cwd: repoRoot, stdin: Buffer.from(content), stdout: "pipe", stderr: "pipe"});
  if (result.exitCode !== 0) throw new Error(`biome could not format ${path}: ${result.stderr.toString()}`);

  return result.stdout.toString();
}
