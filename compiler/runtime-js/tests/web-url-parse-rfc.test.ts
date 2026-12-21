import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {crUrlSnapshot, specUrlSnapshot} from "./support/url-snapshot.js";

const RFC_BASE = "http://a/b/c/d;p?q";

const RFC_REFERENCES = [
  "g:h",
  "g",
  "./g",
  "g/",
  "/g",
  "//g",
  "?y",
  "g?y",
  "#s",
  "g#s",
  "g?y#s",
  ";x",
  "g;x",
  "g;x?y#s",
  "",
  ".",
  "./",
  "..",
  "../",
  "../g",
  "../..",
  "../../",
  "../../g",
  "../../../g",
  "../../../../g",
  "/./g",
  "/../g",
  "g.",
  ".g",
  "g..",
  "..g",
  "./../g",
  "./g/.",
  "g/./h",
  "g/../h",
  "g;x=1/./y",
  "g;x=1/../y",
  "g?y/./x",
  "g?y/../x",
  "g#s/./x",
  "g#s/../x",
  "http:g",
];

const RFC_EXAMPLES: [string, string][] = [
  ["g", "http://a/b/c/g"],
  ["../../../../g", "http://a/g"],
  ["/./g", "http://a/g"],
  ["g;x=1/../y", "http://a/b/c/y"],
  ["g#s/../x", "http://a/b/c/g#s/../x"],
  ["http:g", "http://a/b/c/g"],
  ["", "http://a/b/c/d;p?q"],
];

describe("CrURL resolves RFC 3986 references", () => {
  test.each(RFC_REFERENCES.map((reference): [string] => [reference]))("%p like native URL", (reference) => {
    expect(crUrlSnapshot(reference, RFC_BASE)).toEqual(specUrlSnapshot(reference, RFC_BASE));
  });

  test.each(RFC_EXAMPLES)("%p resolves to %p", (reference, href) => {
    expect(new CrURL(reference, RFC_BASE).href).toBe(href);
  });

  test("a CrURL works as a base", () => {
    expect(new CrURL("../x", new CrURL("http://a/b/c")).href).toBe("http://a/x");
  });
});
