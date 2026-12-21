import {copyFileSync, rmSync} from "node:fs";
import {join} from "node:path";
import {repoRoot} from "../system/process.js";

const LEGAL_FILES = ["LICENSE", "THIRD-PARTY-NOTICES.md"];

type PackageAction = (packageRoot: string) => void;

function clean(packageRoot: string): void {
  rmSync(join(packageRoot, "dist"), {force: true, recursive: true});
}

function copyLegal(packageRoot: string): void {
  for (const name of LEGAL_FILES) copyFileSync(join(repoRoot, name), join(packageRoot, name));
}

function removeLegal(packageRoot: string): void {
  for (const name of LEGAL_FILES) rmSync(join(packageRoot, name), {force: true});
}

const ACTIONS: Readonly<Record<string, PackageAction>> = {
  clean,
  "copy-legal": copyLegal,
  "remove-legal": removeLegal,
};

export default function runPackageFiles(args: readonly string[], packageRoot: string): number {
  const action = ACTIONS[args[0] ?? ""];
  if (!action) {
    console.error(`package-files: expected one of ${Object.keys(ACTIONS).join(", ")}`);

    return 2;
  }

  action(packageRoot);

  return 0;
}
