import {describe, expect, test} from "bun:test";

import type {CrSourceSite} from "../src/cascade/types";
import {collectDiagnostics, FLOAT, WILL_CHANGE} from "./support/diagnostics";

function ignores(pattern: string | RegExp, site: CrSourceSite): boolean {
  const {diagnostics, lines} = collectDiagnostics({ignore: [pattern]});
  diagnostics.drop(site, "unsupported-prop", "float");

  return lines.length === 0;
}

function inFile(file: string): CrSourceSite {
  return {...FLOAT, file};
}

describe("ignore patterns", () => {
  test.each([
    ["will-change", true],
    ["willChange", true],
    ["will", false],
  ])("the property pattern %s ignores will-change: %p", (pattern, ignored) => {
    expect(ignores(pattern, WILL_CHANGE)).toBe(ignored);
  });

  test.each([
    [".a", true],
    ["float: left", true],
    ["dropped", true],
    ["unsupported-prop", true],
    [".b", false],
  ])("the selector, declaration, kind or category pattern %s ignores the finding: %p", (pattern, ignored) => {
    expect(ignores(pattern, FLOAT)).toBe(ignored);
  });

  test.each([
    ["SRC/A.css", "pkg/src/a.css", true],
    ["src/a.css", "src/a.css", true],
    ["src/a.css", "pkg/xsrc/a.css", false],
    ["a.css", "src/a.css", false],
  ])("a path %s matches whole trailing segments in any case, so it ignores %s: %p", (pattern, file, ignored) => {
    expect(ignores(pattern, inFile(file))).toBe(ignored);
  });

  test.each([
    ["src/*.css", "src/a.css", true],
    ["src/*.css", "src/deep/a.css", false],
    ["src/**/x.css", "src/deep/er/x.css", true],
    ["src/**/x.css", "src/x.css", true],
    ["src/**", "pkg/src/deep/a.css", true],
    ["*/a.css", "src/a.css", true],
    ["*/a.css", "src/aXcss", false],
    ["src/(a)*.css", "src/(a)b.css", true],
  ])("the glob %s ignores %s: %p", (pattern, file, ignored) => {
    expect(ignores(pattern, inFile(file))).toBe(ignored);
  });

  test("a regular expression with the g flag matches every finding", () => {
    const {diagnostics, lines} = collectDiagnostics({ignore: [/float/g]});
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    diagnostics.drop({...FLOAT, line: 5}, "unsupported-prop", "float");
    diagnostics.drop({...FLOAT, line: 9}, "unsupported-prop", "float");
    expect(lines).toEqual([]);
    expect(diagnostics.summary()).toBe("3 ignored by config");
  });

  test("ignored findings never fail the build", () => {
    const {diagnostics, lines} = collectDiagnostics({level: "error", ignore: ["float"]});
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    expect(lines).toEqual([]);
    expect(diagnostics.errorSummary()).toBeNull();
    expect(diagnostics.summary()).toBe("1 ignored by config");
  });
});
