import {flag, positionals} from "../cli/args.js";
import {staleFiles, writeGeneratedFile} from "./generated-files.js";
import {TARGETS} from "./targets.js";
import type {GenerateTarget, GeneratedFile} from "./types.js";

const USAGE = `usage: bun run generate [${TARGETS.map((target) => target.name).join("|")}...] [--check]`;

function requestedTargets(names: readonly string[]): GenerateTarget[] | null {
  if (names.length === 0) return [...TARGETS];

  const unknown = names.filter((name) => !TARGETS.some((target) => target.name === name));
  if (unknown.length > 0) {
    console.error(`unknown target: ${unknown.join(", ")}\n${USAGE}`);

    return null;
  }

  return TARGETS.filter((target) => names.includes(target.name));
}

function writeTarget(files: readonly GeneratedFile[]): void {
  const stale = staleFiles(files);
  for (const file of files) {
    if (stale.includes(file)) writeGeneratedFile(file);
    console.log(`${stale.includes(file) ? "[write]" : "[ok]   "} ${file.path}`);
  }
}

function checkTarget(target: GenerateTarget, files: readonly GeneratedFile[]): number {
  const stale = staleFiles(files);
  for (const file of stale) console.error(`[stale] ${file.path}`);
  if (stale.length === 0) console.log(`[ok] ${target.name} matches ${target.source}`);

  return stale.length;
}

function reportStale(count: number, targets: readonly GenerateTarget[]): number {
  if (count === 0) return 0;

  console.error(`\n${count} generated file(s) are stale. Run \`bun run generate ${targets.map((target) => target.name).join(" ")}\` and commit the result.`);

  return 1;
}

export default async function runGenerate(args: readonly string[]): Promise<number> {
  const targets = requestedTargets(positionals(args));
  if (!targets) return 2;

  const check = flag(args, "check");
  let stale = 0;
  for (const target of targets) {
    const files = await target.files();
    if (check) stale += checkTarget(target, files);
    else writeTarget(files);
  }

  return reportStale(stale, targets);
}
