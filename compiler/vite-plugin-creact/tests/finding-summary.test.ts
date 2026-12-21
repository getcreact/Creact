import {describe, expect, test} from "bun:test";

import {CLEAR, collectDiagnostics, FLOAT, WILL_CHANGE} from "./support/diagnostics";

describe("levels and summary", () => {
  test("error prints on the error channel and counts what is left", () => {
    const {diagnostics, lines} = collectDiagnostics({level: "error", ignore: ["clear"]});
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    diagnostics.drop(CLEAR, "unsupported-prop", "clear");
    expect(lines.map((line) => line.level)).toEqual(["error"]);
    expect(diagnostics.errorSummary()).toBe('1 unsupported style feature(s) with diagnostics.level "error". Fix them or add them to diagnostics.ignore.');
  });

  test("off prints nothing and says so in the summary", () => {
    const {diagnostics, lines} = collectDiagnostics({level: "off"});
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    expect(lines).toEqual([]);
    expect(diagnostics.summary()).toBe("dropped 1 unsupported features (1 unsupported properties); diagnostics are off: set diagnostics.level to warn to list each one");
  });

  test("nothing recorded gives no summary", () => {
    expect(collectDiagnostics().diagnostics.summary()).toBeNull();
  });

  test("the parts are joined in a fixed order", () => {
    const {diagnostics} = collectDiagnostics({ignore: ["clear"]});
    diagnostics.warn(WILL_CHANGE, "close enough");
    diagnostics.notImplemented(FLOAT, "floatStart", "floatStart has no effect");
    diagnostics.drop(CLEAR, "unsupported-prop", "clear");
    diagnostics.drop(FLOAT, "unsupported-prop", "float");
    expect(diagnostics.summary()).toBe(
      "dropped 1 unsupported features (1 unsupported properties); 1 declarations compiled but not implemented natively yet (floatStart); 1 approximated; 1 ignored by config",
    );
  });

  test("more than six pending keys end with an ellipsis", () => {
    const {diagnostics} = collectDiagnostics();
    for (const key of ["g", "f", "e", "d", "c", "b", "a"]) {
      diagnostics.notImplemented(FLOAT, key, `${key} has no effect`);
    }

    expect(diagnostics.summary()).toBe("7 declarations compiled but not implemented natively yet (a, b, c, d, e, f, ...)");
  });
});
