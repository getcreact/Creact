import {describe, expect, test} from "bun:test";

import {compileCss, compileDeclarations} from "./support/declaration-diagnostics";

describe("white-space longhands", () => {
  test.each([
    ["white-space-collapse: collapse", "normal"],
    ["white-space-collapse: preserve", "pre-wrap"],
    ["white-space-collapse: preserve-breaks", "pre-line"],
    ["white-space-collapse: break-spaces", "break-spaces"],
    ["text-wrap-mode: wrap", "normal"],
    ["text-wrap-mode: nowrap", "nowrap"],
    ["text-wrap: nowrap", "nowrap"],
    ["text-wrap: wrap", "normal"],
  ])("%s gives whiteSpace %s", (declaration, whiteSpace) => {
    expect(compileDeclarations(declaration)).toEqual({style: {whiteSpace}, diagnostics: []});
  });

  test("a collapse value the runtime cannot express is dropped", () => {
    expect(compileDeclarations("white-space-collapse: preserve-spaces")).toEqual({
      style: {},
      diagnostics: ["dropped: white-space-collapse: unrecognized value [unsupported-value]"],
    });
  });

  test.each(["balance", "pretty", "stable"])("text-wrap: %s wraps normally and notes the approximation", (style) => {
    expect(compileDeclarations(`text-wrap: ${style}`)).toEqual({
      style: {whiteSpace: "normal"},
      diagnostics: [expect.stringMatching(new RegExp(`^approximated: text-wrap: ${style} `))],
    });
  });

  test("text-wrap with a mode and a style uses the mode", () => {
    expect(compileDeclarations("text-wrap: nowrap balance").style).toEqual({whiteSpace: "nowrap"});
  });

  test("text-wrap after white-space: pre keeps the preserved spaces and wraps", () => {
    expect(compileDeclarations("white-space: pre; text-wrap: balance").style).toEqual({whiteSpace: "pre-wrap"});
  });

  test("white-space after text-wrap replaces both halves", () => {
    expect(compileDeclarations("text-wrap: balance; white-space: pre").style).toEqual({whiteSpace: "pre"});
  });

  test.each([".x{white-space: pre-wrap} .x{text-wrap-mode: nowrap}", ".x{white-space-collapse: preserve} .x{text-wrap: nowrap}"])(
    "a wrap mode in a later rule keeps the earlier collapse: %s",
    (css) => {
      expect(compileCss(css).style).toEqual({whiteSpace: "pre"});
    },
  );

  test("inherit only resets the UA white-space", () => {
    expect(compileDeclarations("text-wrap: inherit")).toEqual({style: {whiteSpace: null}, diagnostics: []});
  });
});
