import {afterEach, beforeEach, describe, expect, test} from "bun:test";
import {chmodSync, mkdirSync, mkdtempSync, rmSync, writeFileSync} from "node:fs";
import {tmpdir} from "node:os";
import {delimiter, join, resolve} from "node:path";
import {exeName, existingEnvPath, onPath, repoPath, repoRoot} from "../system/process.js";

describe("exeName", () => {
  test("adds .exe only on Windows", () => {
    expect(exeName("shadercross", true)).toBe("shadercross.exe");
    expect(exeName("shadercross", false)).toBe("shadercross");
  });
});

describe("repoPath", () => {
  test("resolves a relative path against the repo root", () => {
    expect(repoPath(join("build", "docs"))).toBe(join(repoRoot, "build", "docs"));
  });

  test("keeps an absolute path as it is", () => {
    const absolute = resolve(repoRoot, "..", "elsewhere");
    expect(repoPath(absolute)).toBe(absolute);
  });
});

describe("existingEnvPath", () => {
  const name = "CREACT_PROC_TEST_EXE";

  test("returns the variable when it names an existing file", () => {
    const tool = join(repoRoot, "package.json");

    expect(existingEnvPath(name, {[name]: tool})).toBe(tool);
  });

  test("ignores an unset variable", () => {
    expect(existingEnvPath(name, {})).toBeNull();
  });

  test("ignores a variable that names a missing file", () => {
    expect(existingEnvPath(name, {[name]: join(repoRoot, "no-such-tool.exe")})).toBeNull();
  });
});

const posix = process.platform !== "win32";
const toolFile = exeName("tool");

describe("onPath", () => {
  let scratch = "";

  beforeEach(() => {
    scratch = mkdtempSync(join(tmpdir(), "creact-onpath-"));
  });

  afterEach(() => {
    rmSync(scratch, {recursive: true, force: true});
  });

  function dirWith(name: string, make: (path: string) => void): string {
    const dir = join(scratch, name);
    mkdirSync(dir);
    make(join(dir, toolFile));

    return dir;
  }

  function executable(path: string): void {
    writeFileSync(path, "#!/bin/sh\n");
    chmodSync(path, 0o755);
  }

  test("skips a directory with the tool's name earlier on PATH", () => {
    const folder = dirWith("folder", (p) => mkdirSync(p));
    const real = dirWith("real", executable);

    expect(onPath("tool", {PATH: [folder, real].join(delimiter)})).toBe(join(real, toolFile));
  });

  test.if(posix)("skips a file without execute permission earlier on PATH", () => {
    const plain = dirWith("plain", (p) => writeFileSync(p, "not a program\n"));
    const real = dirWith("real", executable);

    expect(onPath("tool", {PATH: [plain, real].join(delimiter)})).toBe(join(real, toolFile));
  });

  test("returns null when nothing on PATH is runnable", () => {
    const folder = dirWith("folder", (p) => mkdirSync(p));

    expect(onPath("tool", {PATH: folder})).toBeNull();
  });
});
