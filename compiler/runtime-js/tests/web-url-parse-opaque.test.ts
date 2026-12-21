import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {crUrlSnapshot, labelledInputs, specUrlSnapshot} from "./support/url-snapshot.js";

const NON_SPECIAL_PATHS = ["x://h/./a/../b", "x:/./a", "x:/.//a", "x:/..//a", "x:/a/..//b", "web+demo:/.//not-a-host/", "non-spec:/"];

const OPAQUE_PATHS = [
  "mailto:user@example.com",
  "mailto:User Name <user@example.com>?subject=Hi There#x y",
  "data:text/plain,hello world",
  "data:text/plain;base64,SGVsbG8=",
  "data:space ?query",
  "data:space  #frag",
  "data:space   ",
  "data:a b c",
  "data:ü\u0001\u007f",
  "javascript:alert(1)",
  "javascript:void(0); // ü",
  "about:blank",
  "about:blank#x",
  "tel:+1-555-0100",
  "urn:isbn:0451450523",
  "sc:ñ",
  "sc:\\../",
  "sc:?x#y",
  "sc:#",
  "a:\t foo.com",
];

const BLOB_URLS = [
  "blob:",
  "blob:https://example.com:8443/uuid",
  "blob:http://example.com/uuid",
  "blob:ftp://example.com/uuid",
  "blob:ws://example.com/uuid",
  "blob:null/uuid",
  "blob:d3958f5c-0777-0845-9dcf-2cb28783acaf",
  "blob:creact/abc",
  "blob:blob:https://example.com/x",
  "blob:file:///x",
  "blob:file:///C:/x",
  "blob:https://user:pass@example.com:443/x",
  "blob:http://[::1]:80/x",
];

describe("CrURL parses non-special and opaque URLs like native URL", () => {
  test.each(labelledInputs(NON_SPECIAL_PATHS))("non-special path %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(OPAQUE_PATHS))("opaque path %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(BLOB_URLS))("blob %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });
});

describe("CrURL opaque paths", () => {
  test("spaces are kept, but not right before a query", () => {
    expect(new CrURL("data:a b ?q").pathname).toBe("a b%20");
  });

  test("the origin is null", () => {
    expect(new CrURL("mailto:x").origin).toBe("null");
  });
});

describe("CrURL blob origins", () => {
  test("an https inner URL gives its origin", () => {
    expect(new CrURL("blob:https://a.com:8443/x").origin).toBe("https://a.com:8443");
  });

  test.each(["blob:ftp://a.com/x", "blob:file:///x"])("%p has a null origin", (input) => {
    expect(new CrURL(input).origin).toBe("null");
  });
});
