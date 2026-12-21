import {describe, expect, test} from "bun:test";

import {parseBoolish, parseScale, queryParam, replaceQueryParam} from "../src/web/host/url.js";

describe("queryParam", () => {
  test.each([
    ["?debugpanel=0&scale=fit", "scale", "fit"],
    ["debugpanel=0&scale=fit", "debugpanel", "0"],
  ])("reads %s from %p with or without the leading question mark", (search, name, value) => {
    expect(queryParam(search, name)).toBe(value);
  });

  test.each([
    ["?debugpanel=0", "scale"],
    ["", "debugpanel"],
  ])("a missing param in %p reads as null", (search, name) => {
    expect(queryParam(search, name)).toBeNull();
  });

  test("a bare key reads as empty", () => {
    expect(queryParam("?debugpanel", "debugpanel")).toBe("");
  });

  test.each(["?title=web+host", "?title=web%20host"])("plus and percent escapes in %p decode", (search) => {
    expect(queryParam(search, "title")).toBe("web host");
  });

  test("a broken percent escape stays as written", () => {
    expect(queryParam("?title=%E0%A4%A", "title")).toBe("%E0%A4%A");
  });
});

describe("replaceQueryParam", () => {
  test.each([
    ["/app?a=1&scale=2&b=3#frag", "scale", "fit", "/app?a=1&b=3&scale=fit#frag"],
    ["/app", "debugpanel", "1", "/app?debugpanel=1"],
    ["/app#frag", "debugpanel", "1", "/app?debugpanel=1#frag"],
  ])("setting %s in %p keeps the other params, their order and the hash", (url, name, value, expected) => {
    expect(replaceQueryParam(url, name, value)).toBe(expected);
  });
});

describe("parseBoolish", () => {
  test.each(["", "1", "true", "ON", " yes ", "show"])("%p reads as true", (value) => {
    expect(parseBoolish(value)).toBe(true);
  });

  test.each(["0", "false", "OFF", " no ", "hide"])("%p reads as false", (value) => {
    expect(parseBoolish(value)).toBe(false);
  });

  test.each(["maybe", null])("%p reads as null", (value) => {
    expect(parseBoolish(value)).toBeNull();
  });
});

describe("parseScale", () => {
  test("accepts fit in any case", () => {
    expect(parseScale("FIT")).toBe("fit");
  });

  test("accepts a positive number", () => {
    expect(parseScale("0.75")).toBe(0.75);
  });

  test.each(["0", "-1", "big", null])("rejects %p", (value) => {
    expect(parseScale(value)).toBeNull();
  });
});
