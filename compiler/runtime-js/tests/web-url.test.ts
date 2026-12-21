import {describe, expect, test} from "bun:test";

import {CrBlob} from "../src/globals/blob.js";
import {blobUrlRegistry} from "../src/globals/blob/url-registry.js";
import {CrURL, installURL} from "../src/globals/url.js";
import {CrURLSearchParams} from "../src/globals/url/search-params.js";

describe("CrURL errors", () => {
  test("an invalid input throws a TypeError naming the input", () => {
    expect(() => new CrURL("nope")).toThrow(new TypeError("Invalid URL: nope"));
  });

  test("an invalid base throws a TypeError", () => {
    expect(() => new CrURL("x", "nope")).toThrow(TypeError);
  });

  test("getters need a real CrURL", () => {
    const fake = Object.create(CrURL.prototype) as CrURL;
    expect(() => fake.href).toThrow(TypeError);
  });
});

describe("CrURL.canParse", () => {
  test.each([
    ["http://a", undefined, true],
    ["x", undefined, false],
    ["x", "http://a/", true],
    ["x", "bad", false],
  ] as [string, string | undefined, boolean][])("%p against %p is %p", (input, base, parses) => {
    expect(CrURL.canParse(input, base)).toBe(parses);
  });
});

describe("CrURL.parse", () => {
  test("returns null for an invalid input", () => {
    expect(CrURL.parse("bad")).toBeNull();
  });

  test("resolves against a base", () => {
    expect(CrURL.parse("y", "http://a/b/")?.href).toBe("http://a/b/y");
  });

  test("returns a CrURL", () => {
    expect(CrURL.parse("http://a")).toBeInstanceOf(CrURL);
  });
});

describe("CrURL serialization", () => {
  const url = new CrURL("http://a/b?c#d");

  test("toString gives the href", () => {
    expect(String(url)).toBe("http://a/b?c#d");
  });

  test("toJSON gives the href", () => {
    expect(JSON.stringify({url})).toBe('{"url":"http://a/b?c#d"}');
  });

  test("reports its DOM class name", () => {
    expect(Object.prototype.toString.call(url)).toBe("[object URL]");
  });

  test("exposes no own keys", () => {
    expect(Object.keys(url)).toEqual([]);
  });
});

describe("CrURL object URLs", () => {
  test("createObjectURL registers the blob under a blob: URL", () => {
    const blob = new CrBlob(["x"]);
    const url = CrURL.createObjectURL(blob);
    expect(new CrURL(url).protocol).toBe("blob:");
    expect(blobUrlRegistry.get(url)).toBe(blob);
  });

  test("revokeObjectURL removes the blob from the registry", () => {
    const url = CrURL.createObjectURL(new CrBlob(["x"]));
    CrURL.revokeObjectURL(url);
    expect(blobUrlRegistry.get(url)).toBeUndefined();
  });

  test("createObjectURL rejects non-blobs", () => {
    expect(() => CrURL.createObjectURL({size: 0, type: ""})).toThrow(TypeError);
  });
});

describe("installURL", () => {
  test("fills missing globals", () => {
    const g: {URL?: unknown; URLSearchParams?: unknown} = {};
    installURL(g);
    expect(g).toEqual({URL: CrURL, URLSearchParams: CrURLSearchParams});
  });

  test("keeps existing globals", () => {
    function NativeURL(): void {}
    function NativeParams(): void {}
    const g = {URL: NativeURL, URLSearchParams: NativeParams};
    installURL(g);
    expect(g).toEqual({URL: NativeURL, URLSearchParams: NativeParams});
  });

  test("replaces non-function placeholders", () => {
    const g: {URL?: unknown; URLSearchParams?: unknown} = {URL: undefined, URLSearchParams: 1};
    installURL(g);
    expect(g).toEqual({URL: CrURL, URLSearchParams: CrURLSearchParams});
  });
});
