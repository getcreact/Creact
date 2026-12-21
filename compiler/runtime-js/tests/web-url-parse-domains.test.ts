import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {crUrlSnapshot, labelledInputs, specUrlSnapshot} from "./support/url-snapshot.js";

const INTERNATIONAL_DOMAINS = [
  "http://münchen.de/",
  "http://MÜNCHEN.de/",
  "http://EXAMPLE.com/",
  "http://ドメイン.テスト/",
  "http://xn--nxasmq6b.com/",
  "http://XN--NXASMQ6B.com/",
  "http://xn--mnchen-3ya.de/",
  "http://faß.de/",
  "http://a。b.c/",
  "http://a．b/",
  "http://a｡b/",
  "http://ｅｘａｍｐｌｅ.com/",
  "http://a\u00adb.com/",
  "http://例え.テスト/",
  "http://日本語.jp/",
  "http://παράδειγμα.δοκιμή/",
  "http://пример.рф/",
  "http://%C3%BC.de/",
  "http://%E2%98%83.net/",
  "http://☃.net/",
  "http://%41.com/",
  "http://a%2Eb/",
  "http://%zz/",
  "http://%25/",
  "http://a%00b/",
  "http://xn--/",
  "http://xn--a.com/",
  "http://xn--ls8h.la/",
  ...[0xad, 0x34f, 0x180b, 0x200b, 0x2060, 0xfe00, 0xfe0f, 0xfeff, 0x130, 0x3a3, 0x3c2, 0x2474, 0xff1c, 0x2115, 0x2163, 0x301].map(
    (codePoint) => `http://a${String.fromCodePoint(codePoint)}b.com/`,
  ),
];

const DOMAIN_SHAPES = [
  "http://example..com/",
  "http://.example.com/",
  "http://example.com./",
  "http://./",
  "http://../",
  "http://a b/",
  "http://a<b/",
  "http://a>b/",
  "http://a^b/",
  "http://a|b/",
  "http://a%b/",
  "http://a\u007fb/",
  "http://a`b/",
  "http://a{b/",
  "http://a'b/",
  "http://a!b/",
  "http://a$b/",
  "http://a_b/",
  "http://a~b/",
  "http://a*b/",
  "http:// /",
  "http://",
  "http:",
  "http://?x",
  "http://#x",
  "https://localhost/",
];

const OPAQUE_HOSTS = [
  "foo://Example.COM/",
  "foo://exa%41mple/",
  "foo://ex ample/",
  "foo://a<b/",
  "foo://a^b/",
  "foo://a|b/",
  "foo://ü/",
  "foo://a\u0001b/",
  "foo://a%zzb/",
  "foo://a$b!c'd/",
  "foo://",
  "foo:///",
  "foo:///x",
  "foo:////x",
  "foo://h:8080/",
  "foo://h:/",
  "git+ssh://git@github.com/user/repo.git",
  "sc://ñ.test/",
  "sc://%/",
  "sc://@/",
  "sc://te@s:t@/",
  "sc://:/",
  "sc://:12/",
  "sc://[/",
  "sc://\\/",
  "sc://]/",
];

describe("CrURL parses hosts like native URL", () => {
  test.each(labelledInputs(INTERNATIONAL_DOMAINS))("international domain %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(DOMAIN_SHAPES))("domain %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(OPAQUE_HOSTS))("opaque host %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });
});

describe("CrURL international domain names", () => {
  test.each([
    ["http://münchen.de", "xn--mnchen-3ya.de"],
    ["http://mu\u0308nchen.de", "xn--mnchen-3ya.de"],
    ["http://ドメイン.テスト", "xn--eckwd4c7c.xn--zckzah"],
    ["http://xn--nxasmq6b.com", "xn--nxasmq6b.com"],
    ["http://a\u3002b\uff0ec\uff61d", "a.b.c.d"],
    ["http://⅒.com", "xn--110-ot0a.com"],
  ])("%p maps to the hostname %p", (input, hostname) => {
    expect(new CrURL(input).hostname).toBe(hostname);
  });

  test("an invalid Punycode label is rejected", () => {
    expect(() => new CrURL("http://xn--ab-/")).toThrow(TypeError);
  });

  test.each(["http://a\u200db.com", "http://a\u200cb.com", "http://xn--ab-m1t.com"])("a joiner outside a joining context in %p is rejected", (input) => {
    expect(() => new CrURL(input)).toThrow(TypeError);
  });

  test.each([
    ["http://क्\u200dष.com", "xn--11b2ezcw70k.com"],
    ["http://می\u200cخواهم.com", "xn--mgbn2ecje63gr19l.com"],
  ])("a joiner after a virama or between joining letters in %p is kept", (input, hostname) => {
    expect(new CrURL(input).hostname).toBe(hostname);
  });

  test.each(["http://⒈com", "http://a⒈b.com", "http://x․y.com"])("a code point that maps to a full stop in %p is rejected", (input) => {
    expect(() => new CrURL(input)).toThrow(TypeError);
  });
});
