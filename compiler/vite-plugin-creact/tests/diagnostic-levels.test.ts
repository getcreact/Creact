import {describe, expect, test} from "bun:test";

import {resolveOptions} from "../src/options";
import type {CrResolvedOptions} from "../src/types";
import {diagnosedSheet, locatedWarnings} from "./support/diagnostics";
import {createAccumulator} from "./support/extract";
import {captureLogger} from "./support/logger";

const FLOAT_AND_WILL_CHANGE = `.a {
  float: left;
  will-change: transform;
}`;

describe("dedupe is by location, not message text", () => {
  test("the same problem in two places is reported twice", () => {
    expect(locatedWarnings(`.a { float: left; }\n.b { float: left; }`)).toEqual([
      "[creact] src/a.css:1:6  .a { float: left }  dropped: float is not supported [unsupported-prop]",
      "[creact] src/a.css:2:6  .b { float: left }  dropped: float is not supported [unsupported-prop]",
    ]);
  });

  test("one declaration that expands into several drops is reported once", () => {
    const {warnings, summary} = diagnosedSheet(`.a { inset: 2ex; }`);

    expect(warnings.filter((warning) => warning.includes("inset: 2ex"))).toEqual(['[creact] src/a.css:1:6  .a { inset: 2ex }  dropped: top: unsupported unit "ex" [unsupported-unit]']);
    expect(summary).toBe("dropped 1 unsupported features (1 unsupported units)");
  });

  test("a recompile does not print the same finding again", () => {
    const warnings: string[] = [];
    const accumulator = createAccumulator();
    accumulator.setLogger(captureLogger((_level, message) => warnings.push(message)));
    accumulator.ingest(`.a { float: left; }`, "a.css");
    accumulator.snapshot();
    accumulator.ingest(`.b { width: 1px; }`, "b.css");
    accumulator.snapshot();

    expect(warnings).toEqual(["[creact] a.css:1:6  .a { float: left }  dropped: float is not supported [unsupported-prop]"]);
    expect(accumulator.flushSummary()).toBe("dropped 1 unsupported features (1 unsupported properties)");
  });
});

describe("levels", () => {
  test("off prints nothing per finding but still summarizes", () => {
    const {warnings, summary} = diagnosedSheet(`.a { float: left; }`, "off");
    const summaryLine = "dropped 1 unsupported features (1 unsupported properties); diagnostics are off: set diagnostics.level to warn to list each one";

    expect(summary).toBe(summaryLine);
    expect(warnings).toEqual([`[creact] ${summaryLine}`]);
  });

  test("error prints findings as errors and produces a build failure", () => {
    const {errors, failure} = diagnosedSheet(`.a { float: left; }`, {level: "error"});

    expect(errors).toEqual(["[creact] src/a.css:1:6  .a { float: left }  dropped: float is not supported [unsupported-prop]"]);
    expect(failure).toBe('1 unsupported style feature(s) with diagnostics.level "error". Fix them or add them to diagnostics.ignore.');
  });

  test("error with nothing to report does not fail", () => {
    expect(diagnosedSheet(`.a { color: red; }`, "error").failure).toBeNull();
  });

  test("warn never fails the build", () => {
    expect(diagnosedSheet(`.a { float: left; }`).failure).toBeNull();
  });
});

describe("ignore list", () => {
  test("a property name silences it and counts it as ignored by config", () => {
    const {warnings, summary} = diagnosedSheet(FLOAT_AND_WILL_CHANGE, {ignore: ["float"]});

    expect(warnings).toEqual(["[creact] 1 ignored by config"]);
    expect(summary).toBe("1 ignored by config");
  });

  test.each([["dropped"], [/^flo/]])("the pattern %p silences the finding", (pattern) => {
    expect(locatedWarnings(FLOAT_AND_WILL_CHANGE, {ignore: [pattern]})).toEqual([]);
  });

  test("a file glob silences the finding and never fails the build", () => {
    const {errors, failure} = diagnosedSheet(FLOAT_AND_WILL_CHANGE, {level: "error", ignore: ["src/**"]});

    expect(errors).toEqual([]);
    expect(failure).toBeNull();
  });

  test("an at-rule name or a declaration silences the finding", () => {
    const {warnings} = diagnosedSheet(`@counter-style x { system: cyclic; }\n.a { float: left; }`, {
      ignore: ["@counter-style", "float: left"],
    });

    expect(warnings).toEqual(["[creact] 2 ignored by config"]);
  });
});

describe("options", () => {
  test("default to warn with no ignores and the overlay on", () => {
    expect(resolveOptions({}).diagnostics).toEqual({level: "warn", ignore: [], overlay: true});
  });

  test("a level string sets the level", () => {
    expect(resolveOptions({diagnostics: "error"}).diagnostics.level).toBe("error");
  });

  test.each([
    ["an unknown level", {diagnostics: "loud" as "warn"}, /diagnostics/],
    ["a non-string ignore entry", {diagnostics: {ignore: [1 as unknown as string]}}, /ignore/],
    ["an unknown key", {diagnostics: {lvl: "warn"} as unknown as CrResolvedOptions["diagnostics"]}, /lvl/],
  ])("reject %s", (_case, options, message) => {
    expect(() => resolveOptions(options)).toThrow(message);
  });
});

describe("at-rules", () => {
  test("an unknown at-rule is reported once, with its name and line", () => {
    const {warnings, summary} = diagnosedSheet(`.a { color: red; }\n@foo x { }`);

    expect(warnings).toEqual([
      "[creact] src/a.css:2:1  @foo x  dropped: @foo rules are not supported, the rule is ignored [unsupported-rule]",
      "[creact] dropped 1 unsupported features (1 unsupported selectors or at-rules)",
    ]);
    expect(summary).toBe("dropped 1 unsupported features (1 unsupported selectors or at-rules)");
  });

  test("an unknown at-rule can be ignored by name", () => {
    expect(locatedWarnings(`@foo x { }`, {ignore: ["@foo"]})).toEqual([]);
  });

  test("an @import left in the CSS says it was not inlined", () => {
    expect(locatedWarnings(`@import "x.css";\n.a { color: red }`)).toEqual([
      '[creact] src/a.css:1:1  @import "x.css"  dropped: @import was not inlined by the bundler, so its rules are missing [unsupported-rule]',
    ]);
  });

  test("an at-rule named like an object member is reported as unknown", () => {
    expect(locatedWarnings(`@constructor x;\n@toString y;`)).toEqual([
      "[creact] src/a.css:1:1  @constructor x  dropped: @constructor rules are not supported, the rule is ignored [unsupported-rule]",
      "[creact] src/a.css:2:1  @toString y  dropped: @toString rules are not supported, the rule is ignored [unsupported-rule]",
    ]);
  });

  test("@-moz-document is named as written", () => {
    expect(locatedWarnings(`@-moz-document url-prefix() { .a { color: red } }`)).toEqual([
      "[creact] src/a.css:1:1  @-moz-document url-prefix()  dropped: @-moz-document rules are not applied [unsupported-rule]",
    ]);
  });

  test("@-moz-document can be ignored by name", () => {
    expect(locatedWarnings(`@-moz-document url-prefix() { .a { color: red } }`, {ignore: ["@-moz-document"]})).toEqual([]);
  });
});
