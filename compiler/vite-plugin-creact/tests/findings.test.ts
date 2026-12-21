import {describe, expect, test} from "bun:test";
import path from "node:path";

import {CLEAR, collectDiagnostics, FLOAT, WILL_CHANGE} from "./support/diagnostics";

describe("finding lines", () => {
  test("a bare property name reads as not supported, a sentence prints as is", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    diagnostics.drop(WILL_CHANGE, "unsupported-value", "will-change needs a transform list");
    expect(messages()).toEqual([
      "[creact] src/a.css:1:6  .a { float: left }  dropped: float is not supported [unsupported-prop]",
      "[creact] src/a.css:2:6  .a { will-change: transform }  dropped: will-change needs a transform list [unsupported-value]",
    ]);
  });

  test("a file id without a position prints the file alone", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.drop("src/a.css", "unsupported-prop", "float");
    expect(messages()).toEqual(["[creact] src/a.css  dropped: float is not supported [unsupported-prop]"]);
  });

  test("warn() is dropped when the message says so and approximated otherwise", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.warn(FLOAT, "float ignored");
    diagnostics.warn(WILL_CHANGE, "grid laid out as a wrapping row");
    expect(messages()).toEqual([
      "[creact] src/a.css:1:6  .a { float: left }  dropped: float ignored [unsupported-value]",
      "[creact] src/a.css:2:6  .a { will-change: transform }  approximated: grid laid out as a wrapping row",
    ]);
  });

  test("note() without a kind is dropped with a category and approximated without", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.note("a.css", {message: "selector dropped", category: "unsupported-rule"});
    diagnostics.note("b.css", {message: "close enough", category: null});
    diagnostics.note("c.css", {message: "later", category: null, kind: "not-implemented"});
    expect(messages()).toEqual([
      "[creact] a.css  dropped: selector dropped [unsupported-rule]",
      "[creact] b.css  approximated: close enough",
      "[creact] c.css  not implemented natively yet: later",
    ]);
  });

  test("a path under the root is printed relative, one outside stays absolute", () => {
    const root = path.resolve("proj");
    const outside = path.resolve("elsewhere", "b.css");
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.root = root;
    diagnostics.drop(path.join(root, "src", "a.css"), "unsupported-prop", "float");
    diagnostics.drop(outside, "unsupported-prop", "float");
    expect(messages()).toEqual([
      "[creact] src/a.css  dropped: float is not supported [unsupported-prop]",
      `[creact] ${outside.replace(/\\/g, "/")}  dropped: float is not supported [unsupported-prop]`,
    ]);
  });

  test.if(process.platform === "win32")("a Windows path is printed with forward slashes", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.root = "C:\\proj";
    diagnostics.drop("C:\\proj\\src\\a.css", "unsupported-prop", "float");
    expect(messages()).toEqual(["[creact] src/a.css  dropped: float is not supported [unsupported-prop]"]);
  });
});

describe("one finding per declaration", () => {
  test("another declaration at the same position is a new finding in the next build", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    diagnostics.startBuild();
    diagnostics.drop(CLEAR, "unsupported-prop", "clear");
    expect(messages()).toEqual([
      "[creact] src/a.css:1:6  .a { float: left }  dropped: float is not supported [unsupported-prop]",
      "[creact] src/a.css:1:6  .a { clear: both }  dropped: clear is not supported [unsupported-prop]",
    ]);
  });

  test("the same finding is printed once per process but counted in every build", () => {
    const {diagnostics, lines} = collectDiagnostics();
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    diagnostics.startBuild();
    expect(diagnostics.summary()).toBeNull();
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    expect(lines).toHaveLength(1);
    expect(diagnostics.summary()).toBe("dropped 1 unsupported features (1 unsupported properties)");
  });

  test("several drops from one declaration collapse into one", () => {
    const {diagnostics, lines} = collectDiagnostics();
    diagnostics.drop(FLOAT, "unsupported-value", "top");
    diagnostics.drop(FLOAT, "unsupported-value", "left");
    expect(lines).toHaveLength(1);
  });

  test("without declaration text the detail tells findings apart", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.drop("a.css", "unsupported-rule", "@page");
    diagnostics.drop("a.css", "unsupported-rule", "@counter-style");
    diagnostics.drop("a.css", "unsupported-rule", "@page");
    expect(messages()).toEqual(["[creact] a.css  dropped: @page [unsupported-rule]", "[creact] a.css  dropped: @counter-style [unsupported-rule]"]);
  });

  test("two missing keys of one declaration are two findings", () => {
    const {diagnostics, messages} = collectDiagnostics();
    diagnostics.notImplemented(FLOAT, "floatStart", "floatStart has no effect");
    diagnostics.notImplemented(FLOAT, "floatEnd", "floatEnd has no effect");
    expect(messages()).toEqual([
      "[creact] src/a.css:1:6  .a { float: left }  not implemented natively yet: floatStart has no effect",
      "[creact] src/a.css:1:6  .a { float: left }  not implemented natively yet: floatEnd has no effect",
    ]);
  });
});
