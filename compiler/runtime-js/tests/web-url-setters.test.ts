import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {snapshotOf, type UrlLike} from "./support/url-snapshot.js";

const SETTER_URLS = [
  "http://user:pass@example.com:8080/a/b?q=1#frag",
  "https://example.com/",
  "http://example.com/",
  "ws://example.com/chat",
  "foo://host/path?q#f",
  "foo://user@host:99/p",
  "foo:/path",
  "foo:opaque path?q#f",
  "mailto:me@example.com",
  "data:space ?query#frag",
  "file:///C:/dir/file",
  "file://server/share",
  "file:///",
  "sc://x/",
  "non-spec:/.//p",
  "http://[::1]/",
  "blob:https://example.com/x",
];

const SETTER_VALUES: Record<string, string[]> = {
  href: ["http://other.com/x", "relative", "", "foo:bar", "file:///x", "http://[bad"],
  protocol: ["https", "http:", "HTTPS", "ftp", "ws", "foo", "file", "data", "b@d", "", "https:junk", "1abc", "a+b", "blob"],
  username: ["", "me", "a b", "a@b:c", "ü", "%41", "x/y?#"],
  password: ["", "secret", "a b", "a@b:c", "ü", ":"],
  host: [
    "",
    "other.com",
    "OTHER.com:81",
    "other.com:80",
    "other.com:",
    "other.com:abc",
    "other.com:99999",
    "other.com/path",
    "other.com?q",
    "other.com#f",
    "[::1]:8",
    "[::1",
    "münchen.de",
    "a b",
    "1.2.3.4.5",
    "0x7f.1",
    "user@host",
    "localhost",
    "%41",
    "\\x",
    ":80",
  ],
  hostname: ["", "other.com", "OTHER.com:81", "other.com/path", "[::1]", "[::1]:8", "münchen.de", "a b", "0x7f.1", "1.2.3.4.5", "localhost", "x?y"],
  port: ["", "81", "80", "443", "8080abc", "abc", "65536", "65535", "0", "00081", " 81", "1/2", "\t81"],
  pathname: ["", "/", "x/y", "/a/../b", "/a b?c#d", "\\a\\b", "%2e%2E", "/ü", "//x", "C|/x", "/C|/x", ".", "..//x"],
  search: ["", "?", "q=1", "?q=1", "??x", "a b&c=d e", "#x", "ü='", "\u0000", "a\tb"],
  hash: ["", "#", "x", "#x", "##x", "a b", "ü", "\u0000", "a\nb"],
};

const SPEC_HOST_PORT_RESULTS: Record<string, string> = {
  "http://user:pass@example.com:8080/a/b?q=1#frag|other.com:80": "http://user:pass@other.com/a/b?q=1#frag",
  "http://user:pass@example.com:8080/a/b?q=1#frag|other.com:99999": "http://user:pass@other.com:8080/a/b?q=1#frag",
  "foo://user@host:99/p|other.com:99999": "foo://user@other.com:99/p",
};

function applySetter(url: UrlLike, setter: string, value: string): UrlLike | "throws" {
  try {
    Reflect.set(url, setter, value);
  } catch (error) {
    expect(error).toBeInstanceOf(TypeError);
    return "throws";
  }

  return snapshotOf(url);
}

function specSetterHref(href: string, setter: string, value: string): string | undefined {
  if (setter === "hostname" && value === "[::1]:8") return href;
  if (setter === "host" && href.startsWith("file:") && value.includes(":")) return href;
  if (setter === "host" && value === "\\x" && href.startsWith("ws:")) return href;
  if (setter === "host") return SPEC_HOST_PORT_RESULTS[`${href}|${value}`];
  if (setter === "pathname" && href === "file://server/share" && value.includes("C|")) return "file://server/C:/x";

  return undefined;
}

function setterCases(): [string, string, string, string][] {
  const cases: [string, string, string, string][] = [];

  for (const href of SETTER_URLS) {
    for (const [setter, values] of Object.entries(SETTER_VALUES)) {
      for (const value of values) {
        cases.push([`${href} .${setter} = ${JSON.stringify(value)}`, href, setter, value]);
      }
    }
  }

  return cases;
}

describe("CrURL setters match native URL", () => {
  test.each(setterCases())("%s", (_, href, setter, value) => {
    const specHref = specSetterHref(href, setter, value);
    const want = specHref === undefined ? applySetter(new URL(href), setter, value) : snapshotOf(new URL(specHref));
    expect(applySetter(new CrURL(href), setter, value)).toEqual(want);
  });
});
