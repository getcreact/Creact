import {describe, expect, test} from "bun:test";

import {CrURL} from "../src/globals/url.js";
import {CrURLSearchParams} from "../src/globals/url/search-params.js";

describe("CrURL.searchParams", () => {
  test("is a CrURLSearchParams over the query", () => {
    const params = new CrURL("http://a/?x=1").searchParams;
    expect(params).toBeInstanceOf(CrURLSearchParams);
    expect(params.get("x")).toBe("1");
  });

  test("is the same object every time", () => {
    const url = new CrURL("http://a/?x=1");
    expect(url.searchParams).toBe(url.searchParams);
  });
});

describe("CrURL.searchParams follows the URL", () => {
  test("setting search replaces the list", () => {
    const url = new CrURL("http://a/?x=1");
    const params = url.searchParams;
    url.search = "?y=2&y=3";
    expect([...params]).toEqual([
      ["y", "2"],
      ["y", "3"],
    ]);
  });

  test("setting an empty search empties the list", () => {
    const url = new CrURL("http://a/?x=1");
    const params = url.searchParams;
    url.search = "";
    expect(params.size).toBe(0);
  });

  test("setting href decodes the new query into the list", () => {
    const url = new CrURL("http://a/?x=1");
    const params = url.searchParams;
    url.href = "http://b/?z=%20+";
    expect(params.get("z")).toBe("  ");
  });

  test("setting hash leaves the list alone", () => {
    const url = new CrURL("http://a/?z=1");
    const params = url.searchParams;
    url.hash = "x";
    expect([...params]).toEqual([["z", "1"]]);
  });

  test("setting search drops tabs and newlines from the list as from the query", () => {
    const url = new CrURL("http://a/");
    url.search = "?a=x\ty&b=1\n2";
    expect(url.search).toBe("?a=xy&b=12");
    expect([...url.searchParams]).toEqual([
      ["a", "xy"],
      ["b", "12"],
    ]);
  });

  test("params keep writing to the URL after href changes", () => {
    const url = new CrURL("http://a/");
    const params = url.searchParams;
    url.href = "http://b/";
    params.append("k", "v");
    expect(url.href).toBe("http://b/?k=v");
  });
});

describe("CrURL.searchParams writes the query", () => {
  test("append adds a form-encoded pair before the fragment", () => {
    const url = new CrURL("http://a/p?x=1#h");
    url.searchParams.append("y", "a b");
    expect(url.href).toBe("http://a/p?x=1&y=a+b#h");
  });

  test("set percent-encodes non-ASCII values", () => {
    const url = new CrURL("http://a/p?x=1&y=2");
    url.searchParams.set("x", "ü");
    expect(url.search).toBe("?x=%C3%BC&y=2");
  });

  test("deleting every pair removes the query", () => {
    const url = new CrURL("http://a/p?x=1&y=2#h");
    url.searchParams.sort();
    url.searchParams.delete("x");
    url.searchParams.delete("y");
    expect(url.href).toBe("http://a/p#h");
  });

  test("emptying params on an opaque path matches native", () => {
    const native = new URL("data:space ?q");
    const ours = new CrURL("data:space ?q");
    native.searchParams.delete("q");
    ours.searchParams.delete("q");
    expect(ours.href).toBe(native.href);
  });
});
