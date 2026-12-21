import {describe, expect, test} from "bun:test";

import {resolveInlineStyleValues} from "../src/reconciler/style/inline-style.js";
import {installStyleGlobalsPerTest} from "./support/style-globals.js";

installStyleGlobalsPerTest({vars: {"cr-gutter": "16px"}, viewport: {width: 1000, height: 500}});

describe("layout lengths with viewport units or min/max/clamp stay live for the native layout", () => {
  test.each([
    ["width", "50vw"],
    ["height", "100dvh"],
    ["marginTop", "2svh"],
  ])("%s passes %s through as CSS text", (prop, value) => {
    expect(resolveInlineStyleValues({[prop]: value})).toEqual({[prop]: value});
  });

  test.each([
    ["width", "min(100%, 600px)"],
    ["maxWidth", "clamp(200px, 50vw, 800px)"],
    ["paddingLeft", "max(1vw, 4px)"],
  ])("%s passes the mixed-unit function %s through", (prop, value) => {
    expect(resolveInlineStyleValues({[prop]: value})).toEqual({[prop]: value});
  });

  test("a live calc() is passed through after var() substitution", () => {
    expect(resolveInlineStyleValues({height: "calc(100vh - var(--cr-gutter))"})).toEqual({height: "calc(100vh - 16px)"});
  });
});

describe("non-layout properties resolve viewport units to px", () => {
  test.each([
    ["borderRadius", "1vw", 10],
    ["fontSize", "2vh", 10],
    ["borderRadius", "min(4px, 1vw)", 4],
    ["borderRadius", "max(4px, 1vw)", 10],
  ])("%s of %s resolves to %d", (prop, value, expected) => {
    expect(resolveInlineStyleValues({[prop]: value})).toEqual({[prop]: expected});
  });
});
