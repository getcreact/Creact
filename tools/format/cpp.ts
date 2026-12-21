import {readFileSync, writeFileSync} from "node:fs";
import {join} from "node:path";
import {format} from "@wasm-fmt/clang-format";
import {flag} from "../cli/args.js";
import {capture, repoRoot} from "../system/process.js";

const CPP_SOURCES = ["runtime/**/*.cpp", "runtime/**/*.h", "runtime/**/*.hpp", "runtime/**/*.mm"];
const UNOWNED_PREFIXES = ["runtime/third_party/"];

function trackedCppFiles(): string[] {
  const listed = capture("git", ["ls-files", "--", ...CPP_SOURCES.map((glob) => `:(glob)${glob}`)]);
  if (!listed.ok) throw new Error(`git ls-files failed: ${listed.combined}`);

  return listed.stdout.split("\n").filter((path) => path !== "" && !UNOWNED_PREFIXES.some((prefix) => path.startsWith(prefix)));
}

function unformattedFiles(): {path: string; formatted: string}[] {
  const style = readFileSync(join(repoRoot, ".clang-format"), "utf8");

  return trackedCppFiles().flatMap((path) => {
    const source = readFileSync(join(repoRoot, path), "utf8");
    const formatted = format(source, path, style);

    return formatted === source ? [] : [{path, formatted}];
  });
}

function checkCppFormat(): number {
  const unformatted = unformattedFiles();
  for (const {path} of unformatted) console.error(`[unformatted] ${path}`);
  if (unformatted.length > 0) {
    console.error(`\n${unformatted.length} C++ file(s) are not formatted. Run bun run format:cpp and commit the result.`);

    return 1;
  }

  console.log("[ok] every C++ source matches .clang-format");

  return 0;
}

function formatCpp(): number {
  for (const {path, formatted} of unformattedFiles()) {
    writeFileSync(join(repoRoot, path), formatted);
    console.log(`[write] ${path}`);
  }

  return 0;
}

export default function runCppFormat(args: readonly string[]): number {
  return flag(args, "check") ? checkCppFormat() : formatCpp();
}
