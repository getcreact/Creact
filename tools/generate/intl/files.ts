import {join} from "node:path";
import type {GeneratedFile} from "../types.js";
import {formatWithBiome} from "./format.js";

const EMIT = join(import.meta.dir, "emit.ts");

const GENERATORS = ["collation", "dates", "lists", "locale-info", "numbers", "zones"];

interface IntlFile {
  path: string;
  content: string;
  format: boolean;
}

async function emit(generator: string): Promise<IntlFile[]> {
  const child = Bun.spawn(["node", "--disable-warning=ExperimentalWarning", EMIT, generator], {stdout: "pipe", stderr: "inherit"});
  const [stdout, exitCode] = await Promise.all([new Response(child.stdout).text(), child.exited]);
  if (exitCode !== 0) throw new Error(`intl: the ${generator} generator failed (exit ${exitCode})`);

  return JSON.parse(stdout);
}

function finished(file: IntlFile): GeneratedFile {
  return {path: file.path, content: file.format ? formatWithBiome(file.path, file.content) : file.content};
}

export default async function intlFiles(): Promise<GeneratedFile[]> {
  const emitted = await Promise.all(GENERATORS.map(emit));

  return emitted.flat().map(finished);
}
