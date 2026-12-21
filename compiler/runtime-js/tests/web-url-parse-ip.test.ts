import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {crUrlSnapshot, labelledInputs, specUrlSnapshot} from "./support/url-snapshot.js";

const IPV4_HOSTS = [
  "http://127.0.0.1/",
  "http://0x7f.1/",
  "http://127.1/",
  "http://0x7F000001/",
  "http://2130706433/",
  "http://017700000001/",
  "http://0177.0.0.1/",
  "http://0x7f.0.0.0x1/",
  "http://1.2.3.4./",
  "http://1.2.3.4../",
  "http://1.2.3.4.5/",
  "http://1.2.3.256/",
  "http://1.2.65536/",
  "http://1.2.65535/",
  "http://1.16777215/",
  "http://1.16777216/",
  "http://4294967295/",
  "http://4294967296/",
  "http://0x100000000/",
  "http://0xffffffff/",
  "http://0x/",
  "http://0x.0x.0/",
  "http://00/",
  "http://09/",
  "http://08.1/",
  "http://0.0.0.0/",
  "http://256.0.0.1/",
  "http://1.2.3.09/",
  "http://foo.0x4/",
  "http://foo.09/",
  "http://foo.1.2/",
  "http://1.2.3.4.foo/",
  "http://0x1g/",
  "http://%31%32%37.0.0.1/",
  "http://１２７.0.0.1/",
  "foo://1.2.3.4/",
  "foo://0x7f.1/",
];

const IPV6_HOSTS = [
  "http://[::1]/",
  "http://[::]/",
  "http://[0:0:0:0:0:0:0:1]/",
  "http://[1:0:0:0:0:0:0:0]/",
  "http://[1:0:0:2:0:0:0:3]/",
  "http://[1:0:0:2:0:0:3:4]/",
  "http://[1:2:3:4:5:6:7:8]/",
  "http://[1:2:3:4:5:6:7:8:9]/",
  "http://[1:2:3:4:5:6:7]/",
  "http://[1::2::3]/",
  "http://[::ffff:1.2.3.4]/",
  "http://[::127.0.0.1]/",
  "http://[1:2:3:4:5:6:1.2.3.4]/",
  "http://[1:2:3:4:5:6:7:1.2.3.4]/",
  "http://[::1.2.3]/",
  "http://[::1.2.3.4.5]/",
  "http://[::01.2.3.4]/",
  "http://[::1.2.3.256]/",
  "http://[::1.]/",
  "http://[ABCD:EF01::]/",
  "http://[0001:0002::0003]/",
  "http://[12345::]/",
  "http://[:1]/",
  "http://[1:]/",
  "http://[::1/",
  "http://::1]/",
  "http://[::1]:8080/",
  "http://[::1]x/",
  "http://[ ::1]/",
  "http://[%3A%3A1]/",
  "http://[::1%25eth0]/",
  "http://[]/",
  "http://[/",
  "foo://[::1]/",
  "foo://[1::2::3]/",
  "file://[::1]/x",
];

describe("CrURL parses IP hosts like native URL", () => {
  test.each(labelledInputs(IPV4_HOSTS))("IPv4 %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });

  test.each(labelledInputs(IPV6_HOSTS))("IPv6 %s", (_, input) => {
    expect(crUrlSnapshot(input)).toEqual(specUrlSnapshot(input));
  });
});

describe("CrURL IPv4 hosts", () => {
  test.each([
    ["http://0x7f.1/", "127.0.0.1"],
    ["http://127.1/", "127.0.0.1"],
    ["http://0300.0250.0.1/", "192.168.0.1"],
  ])("shorthand %p becomes %p", (input, host) => {
    expect(new CrURL(input).host).toBe(host);
  });

  test.each(["http://1.2.3.4.5", "http://0x100000000", "http://foo.09"])("%p is rejected", (input) => {
    expect(() => new CrURL(input)).toThrow(TypeError);
  });

  test("non-special schemes keep numeric hosts as written", () => {
    expect(new CrURL("foo://0x7f.1/").host).toBe("0x7f.1");
  });
});

describe("CrURL IPv6 hosts", () => {
  test.each([
    ["http://[1:0:0:2:0:0:0:3]/", "[1:0:0:2::3]"],
    ["http://[1:0:0:2:0:0:3:4]/", "[1::2:0:0:3:4]"],
    ["http://[0:1:0:1:0:1:0:1]/", "[0:1:0:1:0:1:0:1]"],
  ])("%p compresses the longest zero run to %p", (input, host) => {
    expect(new CrURL(input).host).toBe(host);
  });

  test("an embedded IPv4 address is written as hex pieces", () => {
    expect(new CrURL("http://[::ffff:192.168.0.1]/").host).toBe("[::ffff:c0a8:1]");
  });

  test("an embedded IPv4 address with three parts is rejected", () => {
    expect(() => new CrURL("http://[::1.2.3]/")).toThrow(TypeError);
  });
});
