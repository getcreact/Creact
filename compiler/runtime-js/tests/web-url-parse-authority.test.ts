import {describe, expect, test} from "bun:test";

import {crUrlSnapshot, labelledInputs, specUrlSnapshot} from "./support/url-snapshot.js";

const SCHEMES_AND_PATHS = [
  "http://example.com",
  "http://example.com/",
  "HTTP://EXAMPLE.COM/A/B",
  "http://example.com/a/b/../c/./d",
  "http://example.com/a/%2e/b/%2E%2e/c",
  "http://example.com/a/.%2E/b",
  "http://example.com/a/%2e./b",
  "http://example.com/..",
  "http://example.com/../../a",
  "http://example.com/a/..",
  "http://example.com/a/.",
  "http://example.com/a/b/",
  "http://example.com//a//b",
  "http://example.com/a?b#c",
  "http://example.com?",
  "http://example.com#",
  "http://example.com/?#",
  "http://example.com/path?query=1&b=2#frag",
];

const PORTS = [
  "https://example.com:443/",
  "https://example.com:444/",
  "http://example.com:80/",
  "http://example.com:0080/",
  "http://example.com:/",
  "http://example.com:8080",
  "http://example.com:65535/",
  "http://example.com:65536/",
  "http://example.com:99999999999999/",
  "http://example.com:-1/",
  "http://example.com:8a/",
  "http://example.com: 80/",
  "ws://example.com:80/",
  "ws://example.com:81/",
  "wss://example.com:443/chat",
  "ftp://example.com:21/file",
  "ftp://example.com:22/file",
  "foo://example.com:80/",
  "foo://example.com:0/",
];

const WHITESPACE_AND_SLASHES = [
  "  http://example.com/  ",
  "\u0000\u001fhttp://example.com/\u0001",
  "ht\ttp://exa\nmple.com/p\ra\tth",
  "http://example.com/ a b",
  "http://exa mple.com/",
  "http://example.com/\u007f",
  "http:\\\\example.com\\a\\b",
  "http:/\\example.com/",
  "foo:\\\\example.com\\a",
  "foo://example.com\\a\\b",
  "http:example.com",
  "http:/example.com",
  "http:///example.com",
  "https:////example.com///",
];

const CREDENTIALS = [
  "http://user@example.com/",
  "http://user:pass@example.com/",
  "http://user:@example.com/",
  "http://:pass@example.com/",
  "http://:@example.com/",
  "http://@example.com/",
  "http://a@b@example.com/",
  "http://a:b:c@example.com/",
  "http://us er:pa ss@example.com/",
  "http://ü:ö@example.com/",
  "http://user%40:p%3A@example.com/",
  "http://a/b@c/",
  "http://user@/",
  "http://user:pass@/",
  "foo://user:pass@host/",
  "foo://@host/",
  "http://[::1]@example.com/",
];

describe("CrURL parses like native URL", () => {
  test.each(labelledInputs(SCHEMES_AND_PATHS))("scheme and path %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(PORTS))("port %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(WHITESPACE_AND_SLASHES))("whitespace and slashes %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(CREDENTIALS))("credentials %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });
});
