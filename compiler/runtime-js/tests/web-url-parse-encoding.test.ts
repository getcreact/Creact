import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {crUrlSnapshot, labelledInputs, specUrlSnapshot} from "./support/url-snapshot.js";

const PERCENT_ENCODING = [
  "http://example.com/ü/€/𝄞",
  "http://example.com/%zz/%2/%",
  'http://example.com/"<>`{}^|',
  "http://example.com/?\"<>`{}^|'",
  "foo://example.com/?'",
  "http://example.com/#\"<>`{}^|'",
  "http://example.com/a#b#c",
  "http://example.com/a?b?c",
  "http://example.com/?ü=€",
  "http://example.com/#ü",
  "http://example.com/\u0000\u0001\u001f",
  "http://example.com/?\u0000",
  "http://example.com/#\u0000",
  "http://example.com/a\ud800b",
  "http://example.com/?a\udc00",
  "http://example.com/%00",
  "http://example.com/[]@:!$&'()*+,;=",
  "http://example.com/?[]@:!$&'()*+,;=",
  "foo:/[]@:!$&'()*+,;=",
];

const SCHEMELESS_AND_BROKEN = [
  "",
  " ",
  "abc",
  "//example.com",
  "/path",
  "?q",
  "#f",
  "1http://example.com",
  "-http://x",
  "a+b-c.d://x",
  "a_b://x",
  "ab cd://x",
  "http//example.com",
  ":foo",
  "c:/path",
  "c:\\path",
  "https:",
  "ws:",
  "mailto:",
];

describe("CrURL parses like native URL", () => {
  test.each(labelledInputs(PERCENT_ENCODING))("percent-encoding %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(SCHEMELESS_AND_BROKEN))("scheme-less or broken %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });
});

describe("CrURL encoding", () => {
  test("a lone surrogate becomes an encoded U+FFFD", () => {
    expect(new CrURL("http://a/\ud800").pathname).toBe("/%EF%BF%BD");
  });
});
