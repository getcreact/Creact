import {readFileSync, writeFileSync} from "node:fs";
import {join} from "node:path";
import {repoRoot} from "../system/process.js";
import type {GeneratedFile} from "./types.js";

function committedBytes(path: string): Buffer {
  try {
    return readFileSync(join(repoRoot, path));
  } catch {
    return Buffer.alloc(0);
  }
}

export function isStale(file: GeneratedFile): boolean {
  return !committedBytes(file.path).equals(Buffer.from(file.content));
}

export function staleFiles(files: readonly GeneratedFile[]): GeneratedFile[] {
  return files.filter(isStale);
}

export function writeGeneratedFile(file: GeneratedFile): void {
  writeFileSync(join(repoRoot, file.path), file.content);
}
